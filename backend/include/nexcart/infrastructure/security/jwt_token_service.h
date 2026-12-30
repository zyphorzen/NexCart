#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/domain/auth/token_service.h"

namespace nexcart::infrastructure::security {

class JwtTokenService final : public domain::auth::TokenService {
public:
    JwtTokenService(std::string secret, std::chrono::seconds access_token_ttl, std::chrono::seconds refresh_token_ttl);

    [[nodiscard]] std::string create_access_token(std::uint64_t user_id, std::string_view role) const override;
    [[nodiscard]] std::optional<domain::auth::AccessTokenClaims>
    verify_access_token(std::string_view token) const override;
    [[nodiscard]] std::string create_refresh_token() const override;
    [[nodiscard]] std::string hash_refresh_token(std::string_view token) const override;
    [[nodiscard]] std::chrono::seconds access_token_ttl() const override;
    [[nodiscard]] std::chrono::seconds refresh_token_ttl() const override;

private:
    std::string secret_;
    std::chrono::seconds access_token_ttl_;
    std::chrono::seconds refresh_token_ttl_;
};

}
