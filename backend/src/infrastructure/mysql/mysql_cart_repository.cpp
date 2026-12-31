#include "nexcart/infrastructure/mysql/mysql_cart_repository.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/cart/cart.h"

namespace nexcart::infrastructure::mysql {
namespace {

constexpr int foreign_key_missing_error_code = 1452;
constexpr const char* cart_select_columns = "SELECT id, user_id, created_at, updated_at FROM carts ";
constexpr const char* cart_item_select_columns =
    "SELECT id, cart_id, product_id, quantity, created_at, updated_at FROM cart_items ";

drogon::orm::DbClientPtr require_client(const database::DbClientProvider& provider) {
    auto client = provider();
    if (client == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return client;
}

std::shared_ptr<drogon::orm::Transaction> begin_transaction(const drogon::orm::DbClientPtr& client) {
    auto transaction = client->newTransaction();
    if (transaction == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return transaction;
}

domain::cart::CartItem map_cart_item(const drogon::orm::Row& row) {
    domain::cart::CartItem item;
    item.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    item.cart_id = static_cast<std::uint64_t>(row["cart_id"].as<unsigned long long>());
    item.product_id = static_cast<std::uint64_t>(row["product_id"].as<unsigned long long>());
    item.quantity = static_cast<std::uint32_t>(row["quantity"].as<unsigned long long>());
    item.created_at = row["created_at"].as<std::string>();
    item.updated_at = row["updated_at"].as<std::string>();
    return item;
}

domain::cart::Cart map_cart(const drogon::orm::Row& row) {
    domain::cart::Cart cart;
    cart.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    cart.user_id = static_cast<std::uint64_t>(row["user_id"].as<unsigned long long>());
    cart.created_at = row["created_at"].as<std::string>();
    cart.updated_at = row["updated_at"].as<std::string>();
    return cart;
}

std::vector<domain::cart::CartItem> load_cart_items(drogon::orm::DbClient& client, std::uint64_t cart_id) {
    const auto rows = client.execSqlSync(std::string{cart_item_select_columns} + "WHERE cart_id = ? ORDER BY id ASC",
                                         static_cast<unsigned long long>(cart_id));
    std::vector<domain::cart::CartItem> items;
    items.reserve(rows.size());
    for (const auto& row : rows) {
        items.push_back(map_cart_item(row));
    }
    return items;
}

std::optional<domain::cart::CartItem> load_cart_item(drogon::orm::DbClient& client, std::uint64_t item_id) {
    const auto rows = client.execSqlSync(std::string{cart_item_select_columns} + "WHERE id = ? LIMIT 1",
                                         static_cast<unsigned long long>(item_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_cart_item(rows[0]);
}

bool is_foreign_key_missing(const drogon::orm::DrogonDbException& error) {
    const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
    return sql_error != nullptr && sql_error->errcode() == foreign_key_missing_error_code;
}

}

MysqlCartRepository::MysqlCartRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

domain::cart::Cart MysqlCartRepository::get_or_create_by_user_id(std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    try {
        client->execSqlSync("INSERT IGNORE INTO carts (user_id) VALUES (?)", static_cast<unsigned long long>(user_id));
    } catch (const drogon::orm::DrogonDbException& error) {
        if (is_foreign_key_missing(error)) {
            throw core::AppError(core::ErrorCode::not_found, "User not found.");
        }
        throw;
    }
    const auto rows = client->execSqlSync(std::string{cart_select_columns} + "WHERE user_id = ? LIMIT 1",
                                          static_cast<unsigned long long>(user_id));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::not_found, "User not found.");
    }
    auto cart = map_cart(rows[0]);
    cart.items = load_cart_items(*client, cart.id);
    return cart;
}

std::optional<domain::cart::CartItem> MysqlCartRepository::find_item_for_user(std::uint64_t user_id,
                                                                              std::uint64_t item_id) {
    const auto client = require_client(client_provider_);
    const auto rows = client->execSqlSync(
        "SELECT ci.id, ci.cart_id, ci.product_id, ci.quantity, ci.created_at, ci.updated_at "
        "FROM cart_items ci INNER JOIN carts c ON c.id = ci.cart_id WHERE ci.id = ? AND c.user_id = ? LIMIT 1",
        static_cast<unsigned long long>(item_id), static_cast<unsigned long long>(user_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_cart_item(rows[0]);
}

domain::cart::CartItemMutationResult MysqlCartRepository::add_item(std::uint64_t cart_id, std::uint64_t product_id,
                                                                   std::uint32_t quantity,
                                                                   std::uint32_t available_quantity) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto cart_rows = transaction->execSqlSync("SELECT id FROM carts WHERE id = ? FOR UPDATE",
                                                        static_cast<unsigned long long>(cart_id));
        if (cart_rows.empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Cart not found.");
        }
        const auto existing_rows = transaction->execSqlSync(
            std::string{cart_item_select_columns} + "WHERE cart_id = ? AND product_id = ? FOR UPDATE",
            static_cast<unsigned long long>(cart_id), static_cast<unsigned long long>(product_id));

        domain::cart::CartItemMutationResult result;
        if (!existing_rows.empty()) {
            const auto existing = map_cart_item(existing_rows[0]);
            const auto combined = static_cast<std::uint64_t>(existing.quantity) + quantity;
            if (combined > domain::cart::maximum_cart_item_quantity) {
                throw core::AppError(core::ErrorCode::validation_failed,
                                     std::vector<core::ErrorDetail>{{"quantity", "must not exceed 1000000"}});
            }
            if (combined > available_quantity) {
                throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
            }
            transaction->execSqlSync("UPDATE cart_items SET quantity = ? WHERE id = ?",
                                     static_cast<unsigned long long>(combined),
                                     static_cast<unsigned long long>(existing.id));
            const auto updated = load_cart_item(*transaction, existing.id);
            if (!updated.has_value()) {
                throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated cart item");
            }
            result.item = *updated;
            result.created = false;
        } else {
            if (quantity > domain::cart::maximum_cart_item_quantity) {
                throw core::AppError(core::ErrorCode::validation_failed,
                                     std::vector<core::ErrorDetail>{{"quantity", "must not exceed 1000000"}});
            }
            if (quantity > available_quantity) {
                throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
            }
            std::optional<drogon::orm::Result> insert_result;
            try {
                insert_result.emplace(transaction->execSqlSync(
                    "INSERT INTO cart_items (cart_id, product_id, quantity) VALUES (?, ?, ?)",
                    static_cast<unsigned long long>(cart_id), static_cast<unsigned long long>(product_id),
                    static_cast<unsigned long long>(quantity)));
            } catch (const drogon::orm::DrogonDbException& error) {
                if (is_foreign_key_missing(error)) {
                    throw core::AppError(core::ErrorCode::not_found, "Product not found.");
                }
                throw;
            }
            const auto item_id = static_cast<std::uint64_t>(insert_result->insertId());
            const auto created_item = load_cart_item(*transaction, item_id);
            if (!created_item.has_value()) {
                throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created cart item");
            }
            result.item = *created_item;
            result.created = true;
        }
        transaction->execSqlSync("UPDATE carts SET updated_at = CURRENT_TIMESTAMP WHERE id = ?",
                                 static_cast<unsigned long long>(cart_id));
        return result;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

bool MysqlCartRepository::update_item_quantity(std::uint64_t user_id, std::uint64_t item_id, std::uint32_t quantity) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto rows = transaction->execSqlSync(
            "SELECT ci.cart_id FROM cart_items ci INNER JOIN carts c ON c.id = ci.cart_id "
            "WHERE ci.id = ? AND c.user_id = ? FOR UPDATE",
            static_cast<unsigned long long>(item_id), static_cast<unsigned long long>(user_id));
        if (rows.empty()) {
            return false;
        }
        const auto cart_id = static_cast<std::uint64_t>(rows[0]["cart_id"].as<unsigned long long>());
        transaction->execSqlSync("UPDATE cart_items SET quantity = ? WHERE id = ?",
                                 static_cast<unsigned long long>(quantity), static_cast<unsigned long long>(item_id));
        transaction->execSqlSync("UPDATE carts SET updated_at = CURRENT_TIMESTAMP WHERE id = ?",
                                 static_cast<unsigned long long>(cart_id));
        return true;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

bool MysqlCartRepository::remove_item(std::uint64_t user_id, std::uint64_t item_id) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto rows = transaction->execSqlSync(
            "SELECT ci.cart_id FROM cart_items ci INNER JOIN carts c ON c.id = ci.cart_id "
            "WHERE ci.id = ? AND c.user_id = ? FOR UPDATE",
            static_cast<unsigned long long>(item_id), static_cast<unsigned long long>(user_id));
        if (rows.empty()) {
            return false;
        }
        const auto cart_id = static_cast<std::uint64_t>(rows[0]["cart_id"].as<unsigned long long>());
        transaction->execSqlSync("DELETE FROM cart_items WHERE id = ?", static_cast<unsigned long long>(item_id));
        transaction->execSqlSync("UPDATE carts SET updated_at = CURRENT_TIMESTAMP WHERE id = ?",
                                 static_cast<unsigned long long>(cart_id));
        return true;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

}
