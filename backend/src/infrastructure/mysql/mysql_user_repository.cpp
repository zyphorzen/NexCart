#include "nexcart/infrastructure/mysql/mysql_user_repository.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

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
constexpr const char* user_filter_clause =
    "WHERE (? = '' OR LOCATE(LOWER(?), LOWER(u.email)) > 0 OR LOCATE(LOWER(?), LOWER(u.full_name)) > 0) "
    "AND (? = '' OR r.name = ?) AND (? < 0 OR u.is_active = ?) ";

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

const char* sort_column_for(domain::users::UserSortField field) {
    switch (field) {
    case domain::users::UserSortField::created_at:
        return "u.created_at";
    case domain::users::UserSortField::updated_at:
        return "u.updated_at";
    case domain::users::UserSortField::email:
        return "u.email";
    case domain::users::UserSortField::full_name:
        return "u.full_name";
    }
    return "u.created_at";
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

domain::users::UserListResult MysqlUserRepository::list(const domain::users::UserListQuery& query) {
    const auto client = require_client(client_provider_);
    const std::string search = query.search.value_or("");
    const std::string role = query.role_name.value_or("");
    const int active_filter = query.is_active.has_value() ? (*query.is_active ? 1 : 0) : -1;

    const auto count_rows = client->execSqlSync(
        std::string{"SELECT COUNT(*) AS total_items FROM users u INNER JOIN roles r ON r.id = u.role_id "} +
            user_filter_clause,
        search, search, search, role, role, active_filter, active_filter);
    domain::users::UserListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const char* sort_column = sort_column_for(query.sort_by);
    const char* direction = query.sort_order == domain::users::SortOrder::ascending ? "ASC" : "DESC";
    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows =
        client->execSqlSync(std::string{user_select_columns} + user_filter_clause + "ORDER BY " + sort_column + " " +
                                direction + ", u.id " + direction + " LIMIT ? OFFSET ?",
                            search, search, search, role, role, active_filter, active_filter,
                            static_cast<unsigned long long>(query.per_page), static_cast<unsigned long long>(offset));

    result.users.reserve(rows.size());
    for (const auto& row : rows) {
        result.users.push_back(map_user(row));
    }
    return result;
}

domain::users::User MysqlUserRepository::update(const domain::users::User& user) {
    const auto client = require_client(client_provider_);
    try {
        client->execSqlSync("UPDATE users SET role_id = (SELECT id FROM roles WHERE name = ?), email = ?, "
                            "full_name = ?, phone = ?, is_active = ? WHERE id = ?",
                            user.role_name, user.email, user.full_name, user.phone, user.is_active ? 1 : 0,
                            static_cast<unsigned long long>(user.id));
    } catch (const drogon::orm::DrogonDbException& error) {
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == duplicate_entry_error_code) {
            throw core::AppError(core::ErrorCode::conflict, "An account with this email already exists.");
        }
        throw;
    }

    const auto rows = client->execSqlSync(std::string{user_select_columns} + "WHERE u.id = ? LIMIT 1",
                                          static_cast<unsigned long long>(user.id));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::not_found, "User not found.");
    }
    return map_user(rows[0]);
}

}
