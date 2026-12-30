#include "nexcart/infrastructure/mysql/mysql_category_repository.h"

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
constexpr int foreign_key_constraint_error_code = 1451;
constexpr const char* category_select_columns =
    "SELECT id, parent_id, name, slug, description, is_active, created_at, updated_at FROM categories ";
constexpr const char* category_filter_clause =
    "WHERE (? = '' OR LOCATE(LOWER(?), LOWER(name)) > 0 OR LOCATE(LOWER(?), LOWER(slug)) > 0) "
    "AND (? = 0 OR parent_id = ?) AND (? < 0 OR is_active = ?) ";

drogon::orm::DbClientPtr require_client(const database::DbClientProvider& provider) {
    auto client = provider();
    if (client == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return client;
}

domain::categories::Category map_category(const drogon::orm::Row& row) {
    domain::categories::Category category;
    category.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    if (!row["parent_id"].isNull()) {
        category.parent_id = static_cast<std::uint64_t>(row["parent_id"].as<unsigned long long>());
    }
    category.name = row["name"].as<std::string>();
    category.slug = row["slug"].as<std::string>();
    if (!row["description"].isNull()) {
        category.description = row["description"].as<std::string>();
    }
    category.is_active = row["is_active"].as<bool>();
    category.created_at = row["created_at"].as<std::string>();
    category.updated_at = row["updated_at"].as<std::string>();
    return category;
}

const char* sort_column_for(domain::categories::CategorySortField field) {
    switch (field) {
    case domain::categories::CategorySortField::name:
        return "name";
    case domain::categories::CategorySortField::created_at:
        return "created_at";
    case domain::categories::CategorySortField::updated_at:
        return "updated_at";
    }
    return "name";
}

[[noreturn]] void throw_duplicate_conflict(const drogon::orm::DrogonDbException& error) {
    const std::string_view message = error.base().what();
    if (message.find("uq_categories_name") != std::string_view::npos) {
        throw core::AppError(core::ErrorCode::conflict, "A category with this name already exists.");
    }
    if (message.find("uq_categories_slug") != std::string_view::npos) {
        throw core::AppError(core::ErrorCode::conflict, "A category with this slug already exists.");
    }
    throw core::AppError(core::ErrorCode::conflict, "A category with these values already exists.");
}

}

MysqlCategoryRepository::MysqlCategoryRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

std::optional<domain::categories::Category> MysqlCategoryRepository::find_by_id(std::uint64_t category_id) {
    const auto client = require_client(client_provider_);
    const auto rows = client->execSqlSync(std::string{category_select_columns} + "WHERE id = ? LIMIT 1",
                                          static_cast<unsigned long long>(category_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_category(rows[0]);
}

domain::categories::CategoryListResult
MysqlCategoryRepository::list(const domain::categories::CategoryListQuery& query) {
    const auto client = require_client(client_provider_);
    const std::string search = query.search.value_or("");
    const std::uint64_t parent_filter = query.parent_id.value_or(0);
    const int active_filter = query.is_active.has_value() ? (*query.is_active ? 1 : 0) : -1;

    const auto count_rows =
        client->execSqlSync(std::string{"SELECT COUNT(*) AS total_items FROM categories "} + category_filter_clause,
                            search, search, search, parent_filter, parent_filter, active_filter, active_filter);
    domain::categories::CategoryListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const char* sort_column = sort_column_for(query.sort_by);
    const char* direction = query.sort_order == domain::categories::CategorySortOrder::ascending ? "ASC" : "DESC";
    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows =
        client->execSqlSync(std::string{category_select_columns} + category_filter_clause + "ORDER BY " + sort_column +
                                " " + direction + ", id " + direction + " LIMIT ? OFFSET ?",
                            search, search, search, parent_filter, parent_filter, active_filter, active_filter,
                            static_cast<unsigned long long>(query.per_page), static_cast<unsigned long long>(offset));

    result.categories.reserve(rows.size());
    for (const auto& row : rows) {
        result.categories.push_back(map_category(row));
    }
    return result;
}

domain::categories::Category MysqlCategoryRepository::create(const domain::categories::Category& category) {
    const auto client = require_client(client_provider_);
    std::optional<drogon::orm::Result> insert_result;
    try {
        insert_result.emplace(client->execSqlSync(
            "INSERT INTO categories (parent_id, name, slug, description, is_active) VALUES (?, ?, ?, ?, ?)",
            category.parent_id, category.name, category.slug, category.description, category.is_active ? 1 : 0));
    } catch (const drogon::orm::DrogonDbException& error) {
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == duplicate_entry_error_code) {
            throw_duplicate_conflict(error);
        }
        throw;
    }

    const auto rows = client->execSqlSync(std::string{category_select_columns} + "WHERE id = ? LIMIT 1",
                                          static_cast<unsigned long long>(insert_result->insertId()));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created category");
    }
    return map_category(rows[0]);
}

domain::categories::Category MysqlCategoryRepository::update(const domain::categories::Category& category) {
    const auto client = require_client(client_provider_);
    try {
        client->execSqlSync(
            "UPDATE categories SET parent_id = ?, name = ?, slug = ?, description = ?, is_active = ? WHERE id = ?",
            category.parent_id, category.name, category.slug, category.description, category.is_active ? 1 : 0,
            static_cast<unsigned long long>(category.id));
    } catch (const drogon::orm::DrogonDbException& error) {
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == duplicate_entry_error_code) {
            throw_duplicate_conflict(error);
        }
        throw;
    }

    const auto rows = client->execSqlSync(std::string{category_select_columns} + "WHERE id = ? LIMIT 1",
                                          static_cast<unsigned long long>(category.id));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::not_found, "Category not found.");
    }
    return map_category(rows[0]);
}

bool MysqlCategoryRepository::has_children(std::uint64_t category_id) {
    const auto client = require_client(client_provider_);
    const auto rows = client->execSqlSync("SELECT id FROM categories WHERE parent_id = ? LIMIT 1",
                                          static_cast<unsigned long long>(category_id));
    return !rows.empty();
}

bool MysqlCategoryRepository::remove(std::uint64_t category_id) {
    const auto client = require_client(client_provider_);
    try {
        const auto result =
            client->execSqlSync("DELETE FROM categories WHERE id = ?", static_cast<unsigned long long>(category_id));
        return result.affectedRows() > 0;
    } catch (const drogon::orm::DrogonDbException& error) {
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == foreign_key_constraint_error_code) {
            throw core::AppError(core::ErrorCode::conflict, "Category cannot be deleted while it is in use.");
        }
        throw;
    }
}

}
