#include "nexcart/infrastructure/mysql/mysql_refresh_token_repository.h"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"

namespace nexcart::infrastructure::mysql {
namespace {

drogon::orm::DbClientPtr require_client(const database::DbClientProvider& provider) {
    auto client = provider();
    if (client == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return client;
}

constexpr const char* insert_refresh_token_sql =
    "INSERT INTO refresh_tokens (user_id, token_hash, expires_at) VALUES (?, ?, TIMESTAMPADD(SECOND, ?, "
    "CURRENT_TIMESTAMP))";

}

MysqlRefreshTokenRepository::MysqlRefreshTokenRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

void MysqlRefreshTokenRepository::store(std::uint64_t user_id, std::string_view token_hash, std::chrono::seconds ttl) {
    const auto client = require_client(client_provider_);
    client->execSqlSync(insert_refresh_token_sql, user_id, std::string{token_hash}, ttl.count());
}

std::optional<std::uint64_t> MysqlRefreshTokenRepository::rotate_active_token(std::string_view current_token_hash,
                                                                              std::string_view replacement_token_hash,
                                                                              std::chrono::seconds replacement_ttl) {
    const auto client = require_client(client_provider_);
    const auto revoked = client->execSqlSync(
        "UPDATE refresh_tokens rt INNER JOIN users u ON u.id = rt.user_id SET rt.revoked_at = CURRENT_TIMESTAMP "
        "WHERE rt.token_hash = ? AND rt.revoked_at IS NULL AND rt.expires_at > CURRENT_TIMESTAMP AND u.is_active = 1",
        std::string{current_token_hash});
    if (revoked.affectedRows() == 0) {
        return std::nullopt;
    }

    const auto rows = client->execSqlSync("SELECT user_id FROM refresh_tokens WHERE token_hash = ? LIMIT 1",
                                          std::string{current_token_hash});
    if (rows.empty()) {
        return std::nullopt;
    }
    const auto user_id = static_cast<std::uint64_t>(rows[0]["user_id"].as<unsigned long long>());
    client->execSqlSync(insert_refresh_token_sql, user_id, std::string{replacement_token_hash},
                        replacement_ttl.count());
    return user_id;
}

void MysqlRefreshTokenRepository::revoke(std::string_view token_hash, std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    client->execSqlSync("UPDATE refresh_tokens SET revoked_at = CURRENT_TIMESTAMP WHERE token_hash = ? AND user_id = ? "
                        "AND revoked_at IS NULL",
                        std::string{token_hash}, user_id);
}

}
