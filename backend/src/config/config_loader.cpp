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
constexpr std::string_view default_host = "0.0.0.0";
constexpr std::uint16_t default_port = 8080;
constexpr std::size_t default_threads = 0;
constexpr std::uint32_t max_port = 65535;
constexpr std::uint32_t max_threads = 1024;

std::optional<std::string_view> read_value(const EnvironmentReader& environment, std::string_view key) {
    const auto value = environment(key);
    if (!value.has_value() || value->empty()) {
        return std::nullopt;
    }
    return value;
}

std::expected<std::string, ConfigError> parse_host(const EnvironmentReader& environment) {
    const auto value = read_value(environment, host_key);
    if (!value.has_value()) {
        return std::string{default_host};
    }

    const bool has_whitespace = std::any_of(value->begin(), value->end(), [](char character) {
        return std::isspace(static_cast<unsigned char>(character)) != 0;
    });
    if (has_whitespace) {
        return std::unexpected(ConfigError{std::string{host_key}, "must not contain whitespace"});
    }

    return std::string{*value};
}

std::expected<std::uint16_t, ConfigError> parse_port(const EnvironmentReader& environment) {
    const auto value = read_value(environment, port_key);
    if (!value.has_value()) {
        return default_port;
    }

    std::uint32_t parsed = 0;
    const auto* begin = value->data();
    const auto* end = begin + value->size();
    const auto [ptr, error] = std::from_chars(begin, end, parsed);
    if (error != std::errc{} || ptr != end || parsed == 0 || parsed > max_port) {
        return std::unexpected(ConfigError{std::string{port_key}, "must be an integer between 1 and 65535"});
    }

    return static_cast<std::uint16_t>(parsed);
}

std::expected<std::size_t, ConfigError> parse_threads(const EnvironmentReader& environment) {
    const auto value = read_value(environment, threads_key);
    if (!value.has_value()) {
        return default_threads;
    }

    std::uint32_t parsed = 0;
    const auto* begin = value->data();
    const auto* end = begin + value->size();
    const auto [ptr, error] = std::from_chars(begin, end, parsed);
    if (error != std::errc{} || ptr != end || parsed > max_threads) {
        return std::unexpected(ConfigError{std::string{threads_key}, "must be an integer between 0 and 1024"});
    }

    return static_cast<std::size_t>(parsed);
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

std::expected<AppConfig, ConfigError> load_config(const EnvironmentReader& environment) {
    auto host = parse_host(environment);
    if (!host.has_value()) {
        return std::unexpected(host.error());
    }

    auto port = parse_port(environment);
    if (!port.has_value()) {
        return std::unexpected(port.error());
    }

    auto threads = parse_threads(environment);
    if (!threads.has_value()) {
        return std::unexpected(threads.error());
    }

    return AppConfig{ServerConfig{std::move(*host), *port, *threads}};
}

}
