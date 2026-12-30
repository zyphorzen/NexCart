#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string_view>

namespace nexcart::domain::auth {

class RefreshTokenRepository {
public:
    virtual ~RefreshTokenRepository() = default;

    virtual void store(std::uint64_t user_id, std::string_view token_hash, std::chrono::seconds ttl) = 0;
    [[nodiscard]] virtual std::optional<std::uint64_t> rotate_active_token(std::string_view current_token_hash,
                                                                           std::string_view replacement_token_hash,
                                                                           std::chrono::seconds replacement_ttl) = 0;
    virtual void revoke(std::string_view token_hash, std::uint64_t user_id) = 0;
};

}
