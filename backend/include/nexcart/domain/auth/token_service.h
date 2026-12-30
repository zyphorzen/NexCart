#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace nexcart::domain::auth {

struct AccessTokenClaims {
    std::uint64_t user_id{0};
    std::string role;
};

class TokenService {
public:
    virtual ~TokenService() = default;

    [[nodiscard]] virtual std::string create_access_token(std::uint64_t user_id, std::string_view role) const = 0;
    [[nodiscard]] virtual std::optional<AccessTokenClaims> verify_access_token(std::string_view token) const = 0;
    [[nodiscard]] virtual std::string create_refresh_token() const = 0;
    [[nodiscard]] virtual std::string hash_refresh_token(std::string_view token) const = 0;
    [[nodiscard]] virtual std::chrono::seconds access_token_ttl() const = 0;
    [[nodiscard]] virtual std::chrono::seconds refresh_token_ttl() const = 0;
};

}
