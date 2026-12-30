#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string_view>
#include <system_error>

#include <drogon/drogon.h>

namespace {

constexpr std::uint16_t default_port = 8080;

std::optional<std::uint16_t> parse_port(std::string_view value) {
    std::uint32_t parsed = 0;
    const auto* begin = value.data();
    const auto* end = begin + value.size();
    const auto [ptr, error] = std::from_chars(begin, end, parsed);
    if (error != std::errc{} || ptr != end || parsed == 0 || parsed > 65535) {
        return std::nullopt;
    }
    return static_cast<std::uint16_t>(parsed);
}

std::optional<std::uint16_t> resolve_port() {
    const char* value = std::getenv("NEXCART_PORT");
    if (value == nullptr || value[0] == '\0') {
        return default_port;
    }
    return parse_port(value);
}

}

int main() {
    const auto port = resolve_port();
    if (!port.has_value()) {
        std::cerr << "NEXCART_PORT must be an integer between 1 and 65535\n";
        return EXIT_FAILURE;
    }

    LOG_INFO << "Starting NexCart backend on 0.0.0.0:" << *port;
    drogon::app().addListener("0.0.0.0", *port).run();
    return EXIT_SUCCESS;
}
