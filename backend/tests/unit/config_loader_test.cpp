#include <gtest/gtest.h>

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/config/config_loader.h"

namespace {

using nexcart::config::EnvironmentReader;
using nexcart::config::load_config;

constexpr const char* database_password_key = "NEXCART_DB_PASSWORD";
constexpr const char* test_database_password = "test-password";
constexpr const char* jwt_secret_key = "NEXCART_JWT_SECRET";
constexpr const char* test_jwt_secret = "test-jwt-secret-with-at-least-32-characters";

EnvironmentReader make_reader(std::map<std::string, std::string> values, bool include_default_password = true,
                              bool include_default_jwt_secret = true) {
    if (include_default_password) {
        values.try_emplace(database_password_key, test_database_password);
    }
    if (include_default_jwt_secret) {
        values.try_emplace(jwt_secret_key, test_jwt_secret);
    }
    return [values = std::move(values)](std::string_view key) -> std::optional<std::string_view> {
        const auto iterator = values.find(std::string{key});
        if (iterator == values.end()) {
            return std::nullopt;
        }
        return std::string_view{iterator->second};
    };
}

}

TEST(ConfigLoaderTest, UsesDocumentedDefaultsWhenEnvironmentIsEmpty) {
    const auto config = load_config(make_reader({}));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->server.host, "0.0.0.0");
    EXPECT_EQ(config->server.port, 8080);
    EXPECT_EQ(config->server.threads, 0U);
    EXPECT_EQ(config->database.host, "127.0.0.1");
    EXPECT_EQ(config->database.port, 3306);
    EXPECT_EQ(config->database.name, "nexcart");
    EXPECT_EQ(config->database.username, "nexcart");
    EXPECT_EQ(config->database.password, test_database_password);
    EXPECT_EQ(config->database.connections, 10U);
    EXPECT_EQ(config->database.timeout_seconds, 5U);
    EXPECT_EQ(config->auth.jwt_secret, test_jwt_secret);
    EXPECT_EQ(config->auth.access_token_ttl_seconds, 900U);
    EXPECT_EQ(config->auth.refresh_token_ttl_seconds, 2592000U);
}

TEST(ConfigLoaderTest, ReadsConfiguredServerValues) {
    const auto config = load_config(make_reader({
        {"NEXCART_HOST", "127.0.0.1"},
        {"NEXCART_PORT", "9090"},
        {"NEXCART_THREADS", "4"},
    }));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->server.host, "127.0.0.1");
    EXPECT_EQ(config->server.port, 9090);
    EXPECT_EQ(config->server.threads, 4U);
}

TEST(ConfigLoaderTest, ReadsConfiguredDatabaseValues) {
    const auto config = load_config(make_reader({
        {"NEXCART_DB_HOST", "database.internal"},
        {"NEXCART_DB_PORT", "3307"},
        {"NEXCART_DB_NAME", "nexcart_shop"},
        {"NEXCART_DB_USER", "nexcart_app"},
        {database_password_key, "local-secret"},
        {"NEXCART_DB_CONNECTIONS", "20"},
        {"NEXCART_DB_TIMEOUT_SECONDS", "15"},
    }));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->database.host, "database.internal");
    EXPECT_EQ(config->database.port, 3307);
    EXPECT_EQ(config->database.name, "nexcart_shop");
    EXPECT_EQ(config->database.username, "nexcart_app");
    EXPECT_EQ(config->database.password, "local-secret");
    EXPECT_EQ(config->database.connections, 20U);
    EXPECT_EQ(config->database.timeout_seconds, 15U);
}

TEST(ConfigLoaderTest, LoadsDatabaseConfigurationWithoutAuthenticationSettings) {
    const auto database_config =
        nexcart::config::load_database_config(make_reader({{"NEXCART_DB_NAME", "nexcart_migrate"}}, true, false));

    ASSERT_TRUE(database_config.has_value());
    EXPECT_EQ(database_config->host, "127.0.0.1");
    EXPECT_EQ(database_config->port, 3306);
    EXPECT_EQ(database_config->name, "nexcart_migrate");
    EXPECT_EQ(database_config->username, "nexcart");
    EXPECT_EQ(database_config->password, test_database_password);
}

TEST(ConfigLoaderTest, ReadsConfiguredAuthenticationValues) {
    const auto config = load_config(make_reader({
        {jwt_secret_key, "configured-jwt-secret-with-32-characters"},
        {"NEXCART_JWT_ACCESS_TTL_SECONDS", "600"},
        {"NEXCART_REFRESH_TOKEN_TTL_SECONDS", "86400"},
    }));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->auth.jwt_secret, "configured-jwt-secret-with-32-characters");
    EXPECT_EQ(config->auth.access_token_ttl_seconds, 600U);
    EXPECT_EQ(config->auth.refresh_token_ttl_seconds, 86400U);
}

TEST(ConfigLoaderTest, TreatsEmptyValuesAsUnset) {
    const auto config = load_config(make_reader({
        {"NEXCART_HOST", ""},
        {"NEXCART_PORT", ""},
        {"NEXCART_THREADS", ""},
        {"NEXCART_DB_HOST", ""},
        {"NEXCART_DB_PORT", ""},
        {"NEXCART_DB_NAME", ""},
        {"NEXCART_DB_USER", ""},
        {"NEXCART_DB_CONNECTIONS", ""},
        {"NEXCART_DB_TIMEOUT_SECONDS", ""},
        {"NEXCART_JWT_ACCESS_TTL_SECONDS", ""},
        {"NEXCART_REFRESH_TOKEN_TTL_SECONDS", ""},
    }));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->server.host, "0.0.0.0");
    EXPECT_EQ(config->server.port, 8080);
    EXPECT_EQ(config->server.threads, 0U);
    EXPECT_EQ(config->database.host, "127.0.0.1");
    EXPECT_EQ(config->database.port, 3306);
    EXPECT_EQ(config->database.name, "nexcart");
    EXPECT_EQ(config->database.username, "nexcart");
    EXPECT_EQ(config->database.connections, 10U);
    EXPECT_EQ(config->database.timeout_seconds, 5U);
    EXPECT_EQ(config->auth.jwt_secret, test_jwt_secret);
    EXPECT_EQ(config->auth.access_token_ttl_seconds, 900U);
    EXPECT_EQ(config->auth.refresh_token_ttl_seconds, 2592000U);
}

TEST(ConfigLoaderTest, AcceptsZeroThreadsForAutomaticSelection) {
    const auto config = load_config(make_reader({{"NEXCART_THREADS", "0"}}));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->server.threads, 0U);
}

TEST(ConfigLoaderTest, RejectsInvalidPortValues) {
    for (const std::string value : {"abc", "0", "65536", "8080x", "-1", " 8080"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_PORT", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_PORT");
        EXPECT_EQ(config.error().message, "must be an integer between 1 and 65535");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidThreadValues) {
    for (const std::string value : {"abc", "1025", "4x", "-1", " 4"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_THREADS", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_THREADS");
        EXPECT_EQ(config.error().message, "must be an integer between 0 and 1024");
    }
}

TEST(ConfigLoaderTest, RejectsHostContainingWhitespace) {
    const auto config = load_config(make_reader({{"NEXCART_HOST", "127.0.0.1 "}}));

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error().key, "NEXCART_HOST");
    EXPECT_EQ(config.error().message, "must not contain whitespace");
}

TEST(ConfigLoaderTest, RejectsInvalidDatabasePortValues) {
    for (const std::string value : {"abc", "0", "65536", "3306x"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_DB_PORT", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_DB_PORT");
        EXPECT_EQ(config.error().message, "must be an integer between 1 and 65535");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidDatabaseHostValues) {
    for (const std::string value : {"database host", "db\nhost", "db\thost"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_DB_HOST", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_DB_HOST");
        EXPECT_EQ(config.error().message, "must not contain whitespace");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidDatabaseNameValues) {
    const std::string too_long(65, 'a');
    const std::vector<std::string> values{"1shop", "shop-name", "shop name", "shop.name", "$shop", too_long};
    for (const std::string& value : values) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_DB_NAME", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_DB_NAME");
        EXPECT_EQ(
            config.error().message,
            "must start with a letter or underscore and contain only letters, digits, and underscores (maximum 64 "
            "characters)");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidDatabaseUserValues) {
    const std::string too_long(33, 'u');
    const std::vector<std::string> values{"bad user", "user\nname", too_long};
    for (const std::string& value : values) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_DB_USER", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_DB_USER");
        EXPECT_EQ(config.error().message, "must be 1 to 32 characters without whitespace or control characters");
    }
}

TEST(ConfigLoaderTest, RequiresNonEmptyDatabasePassword) {
    const auto missing_config = load_config(make_reader({}, false));
    ASSERT_FALSE(missing_config.has_value());
    EXPECT_EQ(missing_config.error().key, database_password_key);
    EXPECT_EQ(missing_config.error().message, "is required and must not be empty");

    const auto empty_config = load_config(make_reader({{database_password_key, ""}}, false));
    ASSERT_FALSE(empty_config.has_value());
    EXPECT_EQ(empty_config.error().key, database_password_key);
    EXPECT_EQ(empty_config.error().message, "is required and must not be empty");
}

TEST(ConfigLoaderTest, RejectsInvalidDatabaseConnectionValues) {
    for (const std::string value : {"abc", "0", "65", "10x", "-1"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_DB_CONNECTIONS", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_DB_CONNECTIONS");
        EXPECT_EQ(config.error().message, "must be an integer between 1 and 64");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidDatabaseTimeoutValues) {
    for (const std::string value : {"abc", "0", "301", "5s", "-1"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_DB_TIMEOUT_SECONDS", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_DB_TIMEOUT_SECONDS");
        EXPECT_EQ(config.error().message, "must be an integer between 1 and 300");
    }
}

TEST(ConfigLoaderTest, RequiresJwtSecret) {
    const auto missing_config = load_config(make_reader({}, true, false));
    ASSERT_FALSE(missing_config.has_value());
    EXPECT_EQ(missing_config.error().key, jwt_secret_key);
    EXPECT_EQ(missing_config.error().message, "is required and must not be empty");

    const auto empty_config = load_config(make_reader({{jwt_secret_key, ""}}, true, false));
    ASSERT_FALSE(empty_config.has_value());
    EXPECT_EQ(empty_config.error().key, jwt_secret_key);
    EXPECT_EQ(empty_config.error().message, "is required and must not be empty");
}

TEST(ConfigLoaderTest, RejectsInvalidJwtSecretValues) {
    const std::string too_short(31, 's');
    const std::string too_long(257, 's');
    const std::vector<std::string> values{too_short, too_long, "secret with whitespace inside value", "secret\nvalue"};
    for (const std::string& value : values) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{jwt_secret_key, value}}, true, false));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, jwt_secret_key);
        EXPECT_EQ(config.error().message, "must be 32 to 256 characters without whitespace or control characters");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidAccessTokenTtlValues) {
    for (const std::string value : {"abc", "59", "86401", "900s", "-1"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_JWT_ACCESS_TTL_SECONDS", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_JWT_ACCESS_TTL_SECONDS");
        EXPECT_EQ(config.error().message, "must be an integer between 60 and 86400");
    }
}

TEST(ConfigLoaderTest, RejectsInvalidRefreshTokenTtlValues) {
    for (const std::string value : {"abc", "299", "31536001", "86400s", "-1"}) {
        SCOPED_TRACE(value);
        const auto config = load_config(make_reader({{"NEXCART_REFRESH_TOKEN_TTL_SECONDS", value}}));

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error().key, "NEXCART_REFRESH_TOKEN_TTL_SECONDS");
        EXPECT_EQ(config.error().message, "must be an integer between 300 and 31536000");
    }
}

TEST(ConfigLoaderTest, ReportsTheFirstInvalidSetting) {
    const auto config = load_config(make_reader({
        {"NEXCART_HOST", "bad host"},
        {"NEXCART_PORT", "invalid"},
        {"NEXCART_DB_PORT", "invalid"},
    }));

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error().key, "NEXCART_HOST");
}

TEST(ConfigLoaderTest, ReportsTheFirstInvalidDatabaseSetting) {
    const auto config = load_config(make_reader({
        {"NEXCART_DB_PORT", "invalid"},
        {"NEXCART_DB_NAME", "invalid-name"},
    }));

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error().key, "NEXCART_DB_PORT");
}

TEST(ConfigLoaderTest, ReadsValuesFromTheProcessEnvironment) {
    constexpr const char* name = "NEXCART_CONFIG_LOADER_TEST_VALUE";
    constexpr const char* expected = "configured-value";

    ASSERT_EQ(setenv(name, expected, 1), 0);
    const auto value = nexcart::config::read_process_environment(name);
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, expected);
    ASSERT_EQ(unsetenv(name), 0);

    EXPECT_FALSE(nexcart::config::read_process_environment(name).has_value());
}
