#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include <drogon/orm/DbClient.h>

namespace nexcart::infrastructure::database {

struct MigrationFile {
    std::uint64_t sequence{0};
    std::string version;
    std::filesystem::path path;
    std::string sql;
    std::string checksum;
};

struct MigrationError {
    std::string message;
};

struct MigrationReport {
    std::vector<std::string> applied_versions;
    std::size_t already_applied{0};
};

[[nodiscard]] std::vector<std::string> split_sql_statements(std::string_view sql);
[[nodiscard]] std::expected<std::vector<MigrationFile>, MigrationError>
load_migrations(const std::filesystem::path& directory);
[[nodiscard]] std::expected<MigrationReport, MigrationError> apply_migrations(drogon::orm::DbClient& client,
                                                                              const std::filesystem::path& directory);

}
