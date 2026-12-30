#include <gtest/gtest.h>

#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "nexcart/config/config_loader.h"

namespace {

using nexcart::config::EnvironmentReader;
using nexcart::config::load_config;

EnvironmentReader make_reader(std::map<std::string, std::string> values) {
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

TEST(ConfigLoaderTest, TreatsEmptyValuesAsUnset) {
    const auto config = load_config(make_reader({
        {"NEXCART_HOST", ""},
        {"NEXCART_PORT", ""},
        {"NEXCART_THREADS", ""},
    }));

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->server.host, "0.0.0.0");
    EXPECT_EQ(config->server.port, 8080);
    EXPECT_EQ(config->server.threads, 0U);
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

TEST(ConfigLoaderTest, ReportsTheFirstInvalidSetting) {
    const auto config = load_config(make_reader({
        {"NEXCART_HOST", "bad host"},
        {"NEXCART_PORT", "invalid"},
    }));

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error().key, "NEXCART_HOST");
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
