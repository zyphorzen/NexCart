#include "nexcart/config/config_loader.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace nexcart::config {
namespace {

constexpr std::string_view host_key = "NEXCART_HOST";
constexpr std::string_view port_key = "NEXCART_PORT";
constexpr std::string_view threads_key = "NEXCART_THREADS";
constexpr std::string_view db_host_key = "NEXCART_DB_HOST";
constexpr std::string_view db_port_key = "NEXCART_DB_PORT";
constexpr std::string_view db_name_key = "NEXCART_DB_NAME";
constexpr std::string_view db_user_key = "NEXCART_DB_USER";
constexpr std::string_view db_password_key = "NEXCART_DB_PASSWORD";
constexpr std::string_view db_connections_key = "NEXCART_DB_CONNECTIONS";
constexpr std::string_view db_timeout_key = "NEXCART_DB_TIMEOUT_SECONDS";
constexpr std::string_view jwt_secret_key = "NEXCART_JWT_SECRET";
constexpr std::string_view access_ttl_key = "NEXCART_JWT_ACCESS_TTL_SECONDS";
constexpr std::string_view refresh_ttl_key = "NEXCART_REFRESH_TOKEN_TTL_SECONDS";

constexpr std::string_view default_host = "0.0.0.0";
constexpr std::uint16_t default_port = 8080;
constexpr std::uint32_t default_threads = 0;
constexpr std::uint32_t max_threads = 1024;

constexpr std::string_view default_db_host = "127.0.0.1";
constexpr std::uint16_t default_db_port = 3306;
constexpr std::string_view default_db_name = "nexcart";
constexpr std::string_view default_db_user = "nexcart";
constexpr std::uint32_t default_db_connections = 10;
constexpr std::uint32_t max_db_connections = 64;
constexpr std::uint32_t default_db_timeout_seconds = 5;
constexpr std::uint32_t max_db_timeout_seconds = 300;
constexpr std::size_t max_db_name_length = 64;
constexpr std::size_t max_db_user_length = 32;
constexpr std::uint32_t default_access_ttl_seconds = 900;
constexpr std::uint32_t minimum_access_ttl_seconds = 60;
constexpr std::uint32_t maximum_access_ttl_seconds = 86400;
constexpr std::uint32_t default_refresh_ttl_seconds = 2592000;
constexpr std::uint32_t minimum_refresh_ttl_seconds = 300;
constexpr std::uint32_t maximum_refresh_ttl_seconds = 31536000;
constexpr std::size_t minimum_jwt_secret_length = 32;
constexpr std::size_t maximum_jwt_secret_length = 256;

std::optional<std::string_view> read_value(const EnvironmentReader& environment, std::string_view key) {
    const auto value = environment(key);
    if (!value.has_value() || value->empty()) {
        return std::nullopt;
    }
    return value;
}

bool is_ascii_letter(char character) {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z');
}

bool is_ascii_digit(char character) {
    return character >= '0' && character <= '9';
}

bool has_whitespace_or_control(std::string_view value) {
    return std::any_of(value.begin(), value.end(), [](char character) {
        const auto unsigned_character = static_cast<unsigned char>(character);
        return std::isspace(unsigned_character) != 0 || std::iscntrl(unsigned_character) != 0;
    });
}

std::string range_error_message(std::uint32_t minimum, std::uint32_t maximum) {
    return "must be an integer between " + std::to_string(minimum) + " and " + std::to_string(maximum);
}

std::expected<std::string, ConfigError> parse_host(const EnvironmentReader& environment, std::string_view key,
                                                   std::string_view default_value) {
    const auto value = read_value(environment, key);
    if (!value.has_value()) {
        return std::string{default_value};
    }
    if (has_whitespace_or_control(*value)) {
        return std::unexpected(ConfigError{std::string{key}, "must not contain whitespace"});
    }
    return std::string{*value};
}

std::expected<std::uint32_t, ConfigError> parse_bounded_unsigned(const EnvironmentReader& environment,
                                                                 std::string_view key, std::uint32_t default_value,
                                                                 std::uint32_t minimum, std::uint32_t maximum) {
    const auto value = read_value(environment, key);
    if (!value.has_value()) {
        return default_value;
    }

    std::uint32_t parsed = 0;
    const auto* begin = value->data();
    const auto* end = begin + value->size();
    const auto [ptr, error] = std::from_chars(begin, end, parsed);
    if (error != std::errc{} || ptr != end || parsed < minimum || parsed > maximum) {
        return std::unexpected(ConfigError{std::string{key}, range_error_message(minimum, maximum)});
    }
    return parsed;
}

std::expected<std::uint16_t, ConfigError> parse_port(const EnvironmentReader& environment, std::string_view key,
                                                     std::uint16_t default_value) {
    auto parsed = parse_bounded_unsigned(environment, key, default_value, 1, 65535);
    if (!parsed.has_value()) {
        return std::unexpected(parsed.error());
    }
    return static_cast<std::uint16_t>(*parsed);
}

std::expected<std::size_t, ConfigError> parse_threads(const EnvironmentReader& environment) {
    auto parsed = parse_bounded_unsigned(environment, threads_key, default_threads, 0, max_threads);
    if (!parsed.has_value()) {
        return std::unexpected(parsed.error());
    }
    return static_cast<std::size_t>(*parsed);
}

std::expected<std::string, ConfigError> parse_database_name(const EnvironmentReader& environment) {
    const auto value = read_value(environment, db_name_key);
    if (!value.has_value()) {
        return std::string{default_db_name};
    }

    const bool valid_first_character = !value->empty() && (is_ascii_letter(value->front()) || value->front() == '_');
    const bool valid_remaining_characters = std::all_of(value->begin() + 1, value->end(), [](char character) {
        return is_ascii_letter(character) || is_ascii_digit(character) || character == '_';
    });
    if (value->size() > max_db_name_length || !valid_first_character || !valid_remaining_characters) {
        return std::unexpected(ConfigError{std::string{db_name_key},
                                           "must start with a letter or underscore and contain only letters, "
                                           "digits, and underscores (maximum 64 characters)"});
    }
    return std::string{*value};
}

std::expected<std::string, ConfigError> parse_database_user(const EnvironmentReader& environment) {
    const auto value = read_value(environment, db_user_key);
    if (!value.has_value()) {
        return std::string{default_db_user};
    }

    if (value->size() > max_db_user_length || has_whitespace_or_control(*value)) {
        return std::unexpected(ConfigError{std::string{db_user_key},
                                           "must be 1 to 32 characters without whitespace or control characters"});
    }
    return std::string{*value};
}

std::expected<std::string, ConfigError> parse_database_password(const EnvironmentReader& environment) {
    const auto value = environment(db_password_key);
    if (!value.has_value() || value->empty()) {
        return std::unexpected(ConfigError{std::string{db_password_key}, "is required and must not be empty"});
    }
    return std::string{*value};
}

std::expected<std::size_t, ConfigError> parse_database_connections(const EnvironmentReader& environment) {
    auto parsed =
        parse_bounded_unsigned(environment, db_connections_key, default_db_connections, 1, max_db_connections);
    if (!parsed.has_value()) {
        return std::unexpected(parsed.error());
    }
    return static_cast<std::size_t>(*parsed);
}

std::expected<std::uint32_t, ConfigError> parse_database_timeout(const EnvironmentReader& environment) {
    return parse_bounded_unsigned(environment, db_timeout_key, default_db_timeout_seconds, 1, max_db_timeout_seconds);
}

std::expected<std::string, ConfigError> parse_jwt_secret(const EnvironmentReader& environment) {
    const auto value = environment(jwt_secret_key);
    if (!value.has_value() || value->empty()) {
        return std::unexpected(ConfigError{std::string{jwt_secret_key}, "is required and must not be empty"});
    }
    if (value->size() < minimum_jwt_secret_length || value->size() > maximum_jwt_secret_length ||
        has_whitespace_or_control(*value)) {
        return std::unexpected(ConfigError{std::string{jwt_secret_key},
                                           "must be 32 to 256 characters without whitespace or control characters"});
    }
    return std::string{*value};
}

std::expected<std::uint32_t, ConfigError> parse_access_token_ttl(const EnvironmentReader& environment) {
    return parse_bounded_unsigned(environment, access_ttl_key, default_access_ttl_seconds, minimum_access_ttl_seconds,
                                  maximum_access_ttl_seconds);
}

std::expected<std::uint32_t, ConfigError> parse_refresh_token_ttl(const EnvironmentReader& environment) {
    return parse_bounded_unsigned(environment, refresh_ttl_key, default_refresh_ttl_seconds,
                                  minimum_refresh_ttl_seconds, maximum_refresh_ttl_seconds);
}

std::expected<DatabaseConfig, ConfigError> parse_database_config(const EnvironmentReader& environment) {
    auto db_host = parse_host(environment, db_host_key, default_db_host);
    if (!db_host.has_value()) {
        return std::unexpected(db_host.error());
    }

    auto db_port = parse_port(environment, db_port_key, default_db_port);
    if (!db_port.has_value()) {
        return std::unexpected(db_port.error());
    }

    auto db_name = parse_database_name(environment);
    if (!db_name.has_value()) {
        return std::unexpected(db_name.error());
    }

    auto db_user = parse_database_user(environment);
    if (!db_user.has_value()) {
        return std::unexpected(db_user.error());
    }

    auto db_password = parse_database_password(environment);
    if (!db_password.has_value()) {
        return std::unexpected(db_password.error());
    }

    auto db_connections = parse_database_connections(environment);
    if (!db_connections.has_value()) {
        return std::unexpected(db_connections.error());
    }

    auto db_timeout = parse_database_timeout(environment);
    if (!db_timeout.has_value()) {
        return std::unexpected(db_timeout.error());
    }

    return DatabaseConfig{std::move(*db_host),     *db_port,        std::move(*db_name), std::move(*db_user),
                          std::move(*db_password), *db_connections, *db_timeout};
}

}

std::optional<std::string_view> read_process_environment(std::string_view name) {
    const std::string key{name};
    const char* value = std::getenv(key.c_str());
    if (value == nullptr) {
        return std::nullopt;
    }
    return std::string_view{value};
}

std::expected<DatabaseConfig, ConfigError> load_database_config(const EnvironmentReader& environment) {
    return parse_database_config(environment);
}

std::expected<AppConfig, ConfigError> load_config(const EnvironmentReader& environment) {
    auto host = parse_host(environment, host_key, default_host);
    if (!host.has_value()) {
        return std::unexpected(host.error());
    }

    auto port = parse_port(environment, port_key, default_port);
    if (!port.has_value()) {
        return std::unexpected(port.error());
    }

    auto threads = parse_threads(environment);
    if (!threads.has_value()) {
        return std::unexpected(threads.error());
    }

    auto database_config = parse_database_config(environment);
    if (!database_config.has_value()) {
        return std::unexpected(database_config.error());
    }

    auto jwt_secret = parse_jwt_secret(environment);
    if (!jwt_secret.has_value()) {
        return std::unexpected(jwt_secret.error());
    }

    auto access_ttl = parse_access_token_ttl(environment);
    if (!access_ttl.has_value()) {
        return std::unexpected(access_ttl.error());
    }

    auto refresh_ttl = parse_refresh_token_ttl(environment);
    if (!refresh_ttl.has_value()) {
        return std::unexpected(refresh_ttl.error());
    }

    return AppConfig{
        ServerConfig{std::move(*host), *port, *threads},
        std::move(*database_config),
        AuthConfig{std::move(*jwt_secret), *access_ttl, *refresh_ttl},
    };
}

}
