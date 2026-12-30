#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string_view>

#include "nexcart/domain/auth/refresh_token_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlRefreshTokenRepository final : public domain::auth::RefreshTokenRepository {
public:
    explicit MysqlRefreshTokenRepository(database::DbClientProvider client_provider);

    void store(std::uint64_t user_id, std::string_view token_hash, std::chrono::seconds ttl) override;
    [[nodiscard]] std::optional<std::uint64_t> rotate_active_token(std::string_view current_token_hash,
                                                                   std::string_view replacement_token_hash,
                                                                   std::chrono::seconds replacement_ttl) override;
    void revoke(std::string_view token_hash, std::uint64_t user_id) override;

private:
    database::DbClientProvider client_provider_;
};

}
