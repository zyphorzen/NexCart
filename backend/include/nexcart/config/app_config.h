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

struct DatabaseConfig {
    std::string host{"127.0.0.1"};
    std::uint16_t port{3306};
    std::string name{"nexcart"};
    std::string username{"nexcart"};
    std::string password;
    std::size_t connections{10};
    std::uint32_t timeout_seconds{5};
};

struct AuthConfig {
    std::string jwt_secret;
    std::uint32_t access_token_ttl_seconds{900};
    std::uint32_t refresh_token_ttl_seconds{2592000};
};

struct AppConfig {
    ServerConfig server;
    DatabaseConfig database;
    AuthConfig auth;
};

}
