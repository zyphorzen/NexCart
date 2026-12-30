#include "nexcart/infrastructure/mysql/mysql_user_repository.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"

namespace nexcart::infrastructure::mysql {
namespace {

constexpr int duplicate_entry_error_code = 1062;
constexpr const char* user_select_columns =
    "SELECT u.id, u.role_id, r.name AS role_name, u.email, u.password_hash, u.full_name, u.phone, u.is_active, "
    "u.email_verified_at, u.created_at, u.updated_at FROM users u INNER JOIN roles r ON r.id = u.role_id ";

drogon::orm::DbClientPtr require_client(const database::DbClientProvider& provider) {
    auto client = provider();
    if (client == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return client;
}

domain::users::User map_user(const drogon::orm::Row& row) {
    domain::users::User user;
    user.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    user.role_id = static_cast<std::uint64_t>(row["role_id"].as<unsigned long long>());
    user.role_name = row["role_name"].as<std::string>();
    user.email = row["email"].as<std::string>();
    user.password_hash = row["password_hash"].as<std::string>();
    user.full_name = row["full_name"].as<std::string>();
    if (!row["phone"].isNull()) {
        user.phone = row["phone"].as<std::string>();
    }
    user.is_active = row["is_active"].as<bool>();
    if (!row["email_verified_at"].isNull()) {
        user.email_verified_at = row["email_verified_at"].as<std::string>();
    }
    user.created_at = row["created_at"].as<std::string>();
    user.updated_at = row["updated_at"].as<std::string>();
    return user;
}

}

MysqlUserRepository::MysqlUserRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

std::optional<domain::users::User> MysqlUserRepository::find_by_email(std::string_view email) {
    const auto client = require_client(client_provider_);
    const auto rows =
        client->execSqlSync(std::string{user_select_columns} + "WHERE u.email = ? LIMIT 1", std::string{email});
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_user(rows[0]);
}

std::optional<domain::users::User> MysqlUserRepository::find_by_id(std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    const auto rows = client->execSqlSync(std::string{user_select_columns} + "WHERE u.id = ? LIMIT 1", user_id);
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_user(rows[0]);
}

domain::users::User MysqlUserRepository::create(const domain::users::NewUser& new_user) {
    const auto client = require_client(client_provider_);

    std::optional<drogon::orm::Result> insert_result;
    try {
        insert_result.emplace(client->execSqlSync("INSERT INTO users (role_id, email, password_hash, full_name, phone) "
                                                  "SELECT id, ?, ?, ?, ? FROM roles WHERE name = ?",
                                                  new_user.email, new_user.password_hash, new_user.full_name,
                                                  new_user.phone, new_user.role_name));
    } catch (const drogon::orm::DrogonDbException& error) {
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == duplicate_entry_error_code) {
            throw core::AppError(core::ErrorCode::conflict, "An account with this email already exists.");
        }
        throw;
    }

    if (insert_result->affectedRows() == 0) {
        throw core::AppError(core::ErrorCode::internal_error, "Configured role does not exist");
    }

    const auto rows = client->execSqlSync(std::string{user_select_columns} + "WHERE u.id = ? LIMIT 1",
                                          static_cast<unsigned long long>(insert_result->insertId()));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created user");
    }
    return map_user(rows[0]);
}

}
