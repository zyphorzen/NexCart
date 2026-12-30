#include "nexcart/infrastructure/database/migration_runner.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <drogon/orm/Exception.h>
#include <openssl/evp.h>

namespace nexcart::infrastructure::database {
namespace {

constexpr std::string_view migration_extension = ".sql";
constexpr std::size_t minimum_sequence_digits = 4;
constexpr std::size_t checksum_length = 64;

struct ParsedFilename {
    std::uint64_t sequence;
    std::string version;
};

std::string trim_statement(std::string_view value) {
    const auto is_space = [](char character) { return std::isspace(static_cast<unsigned char>(character)) != 0; };
    std::size_t start = 0;
    while (start < value.size() && is_space(value[start])) {
        ++start;
    }
    std::size_t end = value.size();
    while (end > start && is_space(value[end - 1])) {
        --end;
    }
    return std::string{value.substr(start, end - start)};
}

bool is_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

bool is_lowercase_ascii_letter(char character) {
    return character >= 'a' && character <= 'z';
}

bool is_valid_description_character(char character) {
    return is_lowercase_ascii_letter(character) || is_ascii_digit(character) || character == '_';
}

std::expected<ParsedFilename, std::string> parse_migration_filename(const std::string& filename) {
    if (filename.size() <= migration_extension.size() ||
        filename.compare(filename.size() - migration_extension.size(), migration_extension.size(),
                         migration_extension) != 0) {
        return std::unexpected("migration filename must end with .sql: " + filename);
    }

    const std::string stem = filename.substr(0, filename.size() - migration_extension.size());
    const auto underscore = stem.find('_');
    if (underscore == std::string::npos || underscore < minimum_sequence_digits) {
        return std::unexpected("migration filename must use NNNN_description.sql format: " + filename);
    }

    const std::string_view sequence_text{stem.data(), underscore};
    if (!std::all_of(sequence_text.begin(), sequence_text.end(), is_ascii_digit)) {
        return std::unexpected("migration filename must start with a numeric sequence: " + filename);
    }

    std::uint64_t sequence = 0;
    const auto [ptr, error] =
        std::from_chars(sequence_text.data(), sequence_text.data() + sequence_text.size(), sequence);
    if (error != std::errc{} || ptr != sequence_text.data() + sequence_text.size()) {
        return std::unexpected("migration sequence is invalid or out of range: " + filename);
    }

    const std::string_view description{stem.data() + underscore + 1, stem.size() - underscore - 1};
    if (description.empty() || !std::all_of(description.begin(), description.end(), is_valid_description_character)) {
        return std::unexpected("migration description must contain lowercase letters, digits, or underscores: " +
                               filename);
    }

    return ParsedFilename{sequence, stem};
}

std::optional<std::string> sha256_hex(std::string_view data) {
    using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    const DigestContext context(EVP_MD_CTX_new(), &EVP_MD_CTX_free);
    if (context == nullptr) {
        return std::nullopt;
    }

    unsigned char digest[EVP_MAX_MD_SIZE] = {};
    unsigned int digest_length = 0;
    if (EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(context.get(), data.data(), data.size()) != 1 ||
        EVP_DigestFinal_ex(context.get(), digest, &digest_length) != 1) {
        return std::nullopt;
    }

    constexpr char hexadecimal_digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(digest_length * 2U);
    for (unsigned int index = 0; index < digest_length; ++index) {
        result.push_back(hexadecimal_digits[digest[index] >> 4U]);
        result.push_back(hexadecimal_digits[digest[index] & 0x0FU]);
    }
    return result;
}

std::optional<std::string> read_text_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return std::nullopt;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    if (input.bad()) {
        return std::nullopt;
    }
    return buffer.str();
}

std::string database_error_message(const drogon::orm::DrogonDbException& error) {
    return error.base().what();
}

constexpr const char* create_schema_migrations_table_sql = "CREATE TABLE IF NOT EXISTS schema_migrations ("
                                                           "version VARCHAR(191) NOT NULL, "
                                                           "checksum CHAR(64) NOT NULL, "
                                                           "applied_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP, "
                                                           "PRIMARY KEY (version)"
                                                           ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4";

}

std::vector<std::string> split_sql_statements(std::string_view sql) {
    std::vector<std::string> statements;
    std::string current;
    bool in_single_quote = false;
    bool in_double_quote = false;
    bool in_backtick = false;
    bool escaped = false;

    const auto flush = [&]() {
        std::string statement = trim_statement(current);
        if (!statement.empty()) {
            statements.push_back(std::move(statement));
        }
        current.clear();
    };

    for (char character : sql) {
        if (in_single_quote || in_double_quote) {
            current.push_back(character);
            const char quote_character = in_single_quote ? '\'' : '"';
            if (escaped) {
                escaped = false;
            } else if (character == '\\') {
                escaped = true;
            } else if (character == quote_character) {
                in_single_quote = false;
                in_double_quote = false;
            }
            continue;
        }

        if (in_backtick) {
            current.push_back(character);
            if (character == '`') {
                in_backtick = false;
            }
            continue;
        }

        if (character == '\'') {
            in_single_quote = true;
            current.push_back(character);
            continue;
        }
        if (character == '"') {
            in_double_quote = true;
            current.push_back(character);
            continue;
        }
        if (character == '`') {
            in_backtick = true;
            current.push_back(character);
            continue;
        }
        if (character == ';') {
            flush();
            continue;
        }
        current.push_back(character);
    }

    flush();
    return statements;
}

std::expected<std::vector<MigrationFile>, MigrationError> load_migrations(const std::filesystem::path& directory) {
    try {
        if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory)) {
            return std::unexpected(MigrationError{"migrations directory does not exist: " + directory.string()});
        }

        std::vector<MigrationFile> migrations;
        std::map<std::uint64_t, std::string> seen_sequences;

        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (!entry.is_regular_file() || entry.path().extension() != migration_extension) {
                continue;
            }

            const std::string filename = entry.path().filename().string();
            const auto parsed = parse_migration_filename(filename);
            if (!parsed.has_value()) {
                return std::unexpected(MigrationError{parsed.error()});
            }

            const auto [existing, inserted] = seen_sequences.emplace(parsed->sequence, filename);
            if (!inserted) {
                return std::unexpected(MigrationError{"duplicate migration sequence " +
                                                      std::to_string(parsed->sequence) + " in " + existing->second +
                                                      " and " + filename});
            }

            auto sql = read_text_file(entry.path());
            if (!sql.has_value()) {
                return std::unexpected(MigrationError{"failed to read migration file: " + entry.path().string()});
            }
            if (split_sql_statements(*sql).empty()) {
                return std::unexpected(MigrationError{"migration contains no SQL statements: " + filename});
            }

            auto checksum = sha256_hex(*sql);
            if (!checksum.has_value() || checksum->size() != checksum_length) {
                return std::unexpected(MigrationError{"failed to compute checksum for migration: " + filename});
            }

            migrations.push_back(
                MigrationFile{parsed->sequence, parsed->version, entry.path(), std::move(*sql), std::move(*checksum)});
        }

        std::sort(migrations.begin(), migrations.end(),
                  [](const MigrationFile& left, const MigrationFile& right) { return left.sequence < right.sequence; });
        return migrations;
    } catch (const std::filesystem::filesystem_error& error) {
        return std::unexpected(MigrationError{std::string{"failed to read migrations directory: "} + error.what()});
    }
}

std::expected<MigrationReport, MigrationError> apply_migrations(drogon::orm::DbClient& client,
                                                                const std::filesystem::path& directory) {
    auto migrations = load_migrations(directory);
    if (!migrations.has_value()) {
        return std::unexpected(migrations.error());
    }

    try {
        client.execSqlSync(create_schema_migrations_table_sql);

        std::map<std::string, std::string> applied_migrations;
        const auto applied_result = client.execSqlSync("SELECT version, checksum FROM schema_migrations");
        for (const auto& row : applied_result) {
            applied_migrations.emplace(row["version"].as<std::string>(), row["checksum"].as<std::string>());
        }

        std::map<std::string, const MigrationFile*> local_migrations;
        for (const auto& migration : *migrations) {
            local_migrations.emplace(migration.version, &migration);
        }

        for (const auto& [version, checksum] : applied_migrations) {
            const auto local = local_migrations.find(version);
            if (local == local_migrations.end()) {
                return std::unexpected(
                    MigrationError{"applied migration is missing from the migrations directory: " + version});
            }
            if (local->second->checksum != checksum) {
                return std::unexpected(MigrationError{"checksum mismatch for applied migration " + version +
                                                      "; applied migration files must not be modified"});
            }
        }

        MigrationReport report;
        for (const auto& migration : *migrations) {
            if (applied_migrations.contains(migration.version)) {
                ++report.already_applied;
                continue;
            }

            const auto statements = split_sql_statements(migration.sql);
            for (std::size_t index = 0; index < statements.size(); ++index) {
                try {
                    client.execSqlSync(statements[index]);
                } catch (const drogon::orm::DrogonDbException& error) {
                    return std::unexpected(MigrationError{"failed to apply migration " + migration.version +
                                                          " statement " + std::to_string(index + 1) + ": " +
                                                          database_error_message(error)});
                }
            }

            try {
                client.execSqlSync("INSERT INTO schema_migrations (version, checksum) VALUES (?, ?)", migration.version,
                                   migration.checksum);
            } catch (const drogon::orm::DrogonDbException& error) {
                return std::unexpected(MigrationError{"failed to record migration " + migration.version + ": " +
                                                      database_error_message(error)});
            }

            report.applied_versions.push_back(migration.version);
        }

        return report;
    } catch (const drogon::orm::DrogonDbException& error) {
        return std::unexpected(MigrationError{std::string{"database error: "} + database_error_message(error)});
    }
}

}
