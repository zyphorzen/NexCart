#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace nexcart::config {

struct ServerConfig {
    std::string host{"0.0.0.0"};
    std::uint16_t port{8080};
    std::size_t threads{0};
};

struct AppConfig {
    ServerConfig server;
};

}
