#include "nexcart/infrastructure/mysql/mysql_order_repository.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"
#include "nexcart/domain/orders/order_repository.h"

namespace nexcart::infrastructure::mysql {
namespace {

constexpr const char* order_select_columns =
    "SELECT id, user_id, status, subtotal, total_amount, shipping_recipient_name, shipping_phone, "
    "shipping_address_line_1, shipping_address_line_2, shipping_city, shipping_state, shipping_postal_code, "
    "shipping_country_code, cancelled_at, created_at, updated_at FROM orders ";
constexpr const char* order_item_select_columns =
    "SELECT id, order_id, product_id, product_name, product_slug, product_sku, unit_price, quantity, line_total, "
    "created_at, updated_at FROM order_items ";
constexpr const char* order_filter_clause = "WHERE (? = '' OR status = ?) AND (? = 0 OR user_id = ?) ";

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

domain::orders::OrderItem map_order_item(const drogon::orm::Row& row) {
    domain::orders::OrderItem item;
    item.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    item.order_id = static_cast<std::uint64_t>(row["order_id"].as<unsigned long long>());
    item.product_id = static_cast<std::uint64_t>(row["product_id"].as<unsigned long long>());
    item.product_name = row["product_name"].as<std::string>();
    item.product_slug = row["product_slug"].as<std::string>();
    item.product_sku = row["product_sku"].as<std::string>();
    item.unit_price = row["unit_price"].as<std::string>();
    item.quantity = static_cast<std::uint32_t>(row["quantity"].as<unsigned long long>());
    item.line_total = row["line_total"].as<std::string>();
    item.created_at = row["created_at"].as<std::string>();
    item.updated_at = row["updated_at"].as<std::string>();
    return item;
}

domain::orders::Order map_order(const drogon::orm::Row& row) {
    domain::orders::Order order;
    order.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    order.user_id = static_cast<std::uint64_t>(row["user_id"].as<unsigned long long>());
    const auto status = domain::orders::parse_order_status(row["status"].as<std::string>());
    if (!status.has_value()) {
        throw core::AppError(core::ErrorCode::internal_error);
    }
    order.status = *status;
    order.subtotal = row["subtotal"].as<std::string>();
    order.total_amount = row["total_amount"].as<std::string>();
    order.shipping_address.recipient_name = row["shipping_recipient_name"].as<std::string>();
    order.shipping_address.phone = row["shipping_phone"].as<std::string>();
    order.shipping_address.address_line_1 = row["shipping_address_line_1"].as<std::string>();
    if (!row["shipping_address_line_2"].isNull()) {
        order.shipping_address.address_line_2 = row["shipping_address_line_2"].as<std::string>();
    }
    order.shipping_address.city = row["shipping_city"].as<std::string>();
    if (!row["shipping_state"].isNull()) {
        order.shipping_address.state = row["shipping_state"].as<std::string>();
    }
    order.shipping_address.postal_code = row["shipping_postal_code"].as<std::string>();
    order.shipping_address.country_code = row["shipping_country_code"].as<std::string>();
    if (!row["cancelled_at"].isNull()) {
        order.cancelled_at = row["cancelled_at"].as<std::string>();
    }
    order.created_at = row["created_at"].as<std::string>();
    order.updated_at = row["updated_at"].as<std::string>();
    return order;
}

std::vector<domain::orders::OrderItem> load_order_items(drogon::orm::DbClient& client, std::uint64_t order_id) {
    const auto rows = client.execSqlSync(std::string{order_item_select_columns} + "WHERE order_id = ? ORDER BY id ASC",
                                         static_cast<unsigned long long>(order_id));
    std::vector<domain::orders::OrderItem> items;
    items.reserve(rows.size());
    for (const auto& row : rows) {
        items.push_back(map_order_item(row));
    }
    return items;
}

std::optional<domain::orders::Order> load_order(drogon::orm::DbClient& client, std::uint64_t order_id,
                                                std::optional<std::uint64_t> user_id) {
    std::optional<drogon::orm::Result> rows;
    if (user_id.has_value()) {
        rows.emplace(client.execSqlSync(std::string{order_select_columns} + "WHERE id = ? AND user_id = ? LIMIT 1",
                                        static_cast<unsigned long long>(order_id),
                                        static_cast<unsigned long long>(*user_id)));
    } else {
        rows.emplace(client.execSqlSync(std::string{order_select_columns} + "WHERE id = ? LIMIT 1",
                                        static_cast<unsigned long long>(order_id)));
    }
    if (rows->empty()) {
        return std::nullopt;
    }
    auto order = map_order((*rows)[0]);
    order.items = load_order_items(client, order.id);
    return order;
}

const char* sort_column_for(domain::orders::OrderSortField field) {
    switch (field) {
    case domain::orders::OrderSortField::created_at:
        return "created_at";
    case domain::orders::OrderSortField::updated_at:
        return "updated_at";
    case domain::orders::OrderSortField::total_amount:
        return "total_amount";
    }
    return "created_at";
}

}

MysqlOrderRepository::MysqlOrderRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

domain::orders::Order MysqlOrderRepository::create_from_cart(const domain::orders::OrderDraft& draft) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto cart_rows = transaction->execSqlSync("SELECT id FROM carts WHERE id = ? AND user_id = ? FOR UPDATE",
                                                        static_cast<unsigned long long>(draft.cart_id),
                                                        static_cast<unsigned long long>(draft.user_id));
        if (cart_rows.empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Cart not found.");
        }
        const auto current_rows = transaction->execSqlSync(
            "SELECT product_id, quantity FROM cart_items WHERE cart_id = ? ORDER BY id ASC FOR UPDATE",
            static_cast<unsigned long long>(draft.cart_id));
        if (current_rows.empty()) {
            throw core::AppError(core::ErrorCode::validation_failed,
                                 std::vector<core::ErrorDetail>{{"cart", "must contain at least one item"}});
        }
        if (current_rows.size() != draft.items.size()) {
            throw core::AppError(core::ErrorCode::conflict, "Cart has changed. Please refresh and try again.");
        }
        for (std::size_t index = 0; index < draft.items.size(); ++index) {
            const auto product_id =
                static_cast<std::uint64_t>(current_rows[index]["product_id"].as<unsigned long long>());
            const auto quantity = static_cast<std::uint32_t>(current_rows[index]["quantity"].as<unsigned long long>());
            if (product_id != draft.items[index].product_id || quantity != draft.items[index].quantity) {
                throw core::AppError(core::ErrorCode::conflict, "Cart has changed. Please refresh and try again.");
            }
        }

        for (const auto& item : draft.items) {
            const auto product_rows = transaction->execSqlSync("SELECT is_active FROM products WHERE id = ? FOR UPDATE",
                                                               static_cast<unsigned long long>(item.product_id));
            if (product_rows.empty() || !product_rows[0]["is_active"].as<bool>()) {
                throw core::AppError(core::ErrorCode::conflict, "Product is not available.");
            }
            transaction->execSqlSync("INSERT IGNORE INTO inventory_items (product_id) VALUES (?)",
                                     static_cast<unsigned long long>(item.product_id));
            const auto inventory_rows = transaction->execSqlSync(
                "SELECT quantity_on_hand, quantity_reserved FROM inventory_items WHERE product_id = ? FOR UPDATE",
                static_cast<unsigned long long>(item.product_id));
            if (inventory_rows.empty()) {
                throw core::AppError(core::ErrorCode::internal_error);
            }
            const auto on_hand =
                static_cast<std::uint64_t>(inventory_rows[0]["quantity_on_hand"].as<unsigned long long>());
            const auto reserved =
                static_cast<std::uint64_t>(inventory_rows[0]["quantity_reserved"].as<unsigned long long>());
            if (on_hand < reserved || on_hand - reserved < item.quantity) {
                throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
            }
            transaction->execSqlSync(
                "UPDATE inventory_items SET quantity_reserved = quantity_reserved + ? WHERE product_id = ?",
                static_cast<unsigned long long>(item.quantity), static_cast<unsigned long long>(item.product_id));
        }

        const auto insert_result = transaction->execSqlSync(
            "INSERT INTO orders (user_id, status, subtotal, total_amount, shipping_recipient_name, shipping_phone, "
            "shipping_address_line_1, shipping_address_line_2, shipping_city, shipping_state, shipping_postal_code, "
            "shipping_country_code) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
            static_cast<unsigned long long>(draft.user_id),
            std::string{domain::orders::to_string(domain::orders::OrderStatus::pending)}, draft.subtotal,
            draft.total_amount, draft.shipping_address.recipient_name, draft.shipping_address.phone,
            draft.shipping_address.address_line_1, draft.shipping_address.address_line_2, draft.shipping_address.city,
            draft.shipping_address.state, draft.shipping_address.postal_code, draft.shipping_address.country_code);
        const auto order_id = static_cast<std::uint64_t>(insert_result.insertId());
        for (const auto& item : draft.items) {
            transaction->execSqlSync(
                "INSERT INTO order_items (order_id, product_id, product_name, product_slug, product_sku, unit_price, "
                "quantity, line_total) VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                static_cast<unsigned long long>(order_id), static_cast<unsigned long long>(item.product_id),
                item.product_name, item.product_slug, item.product_sku, item.unit_price,
                static_cast<unsigned long long>(item.quantity), item.line_total);
        }
        transaction->execSqlSync("DELETE FROM cart_items WHERE cart_id = ?",
                                 static_cast<unsigned long long>(draft.cart_id));
        transaction->execSqlSync("UPDATE carts SET updated_at = CURRENT_TIMESTAMP WHERE id = ?",
                                 static_cast<unsigned long long>(draft.cart_id));

        const auto created = load_order(*transaction, order_id, std::nullopt);
        if (!created.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created order");
        }
        return *created;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

std::optional<domain::orders::Order> MysqlOrderRepository::find_by_id(std::uint64_t order_id) {
    const auto client = require_client(client_provider_);
    return load_order(*client, order_id, std::nullopt);
}

std::optional<domain::orders::Order> MysqlOrderRepository::find_by_id_for_user(std::uint64_t order_id,
                                                                               std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    return load_order(*client, order_id, std::optional<std::uint64_t>{user_id});
}

domain::orders::OrderListResult MysqlOrderRepository::list(const domain::orders::OrderListQuery& query) {
    const auto client = require_client(client_provider_);
    const std::string status_filter =
        query.status.has_value() ? std::string{domain::orders::to_string(*query.status)} : std::string{};
    const std::uint64_t user_filter = query.user_id.value_or(0U);
    const auto count_rows = client->execSqlSync(
        std::string{"SELECT COUNT(*) AS total_items FROM orders "} + order_filter_clause, status_filter, status_filter,
        static_cast<unsigned long long>(user_filter), static_cast<unsigned long long>(user_filter));
    domain::orders::OrderListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const char* sort_column = sort_column_for(query.sort_by);
    const char* direction = query.sort_order == domain::orders::OrderSortOrder::ascending ? "ASC" : "DESC";
    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows =
        client->execSqlSync(std::string{order_select_columns} + order_filter_clause + "ORDER BY " + sort_column + " " +
                                direction + ", id " + direction + " LIMIT ? OFFSET ?",
                            status_filter, status_filter, static_cast<unsigned long long>(user_filter),
                            static_cast<unsigned long long>(user_filter),
                            static_cast<unsigned long long>(query.per_page), static_cast<unsigned long long>(offset));
    result.orders.reserve(rows.size());
    for (const auto& row : rows) {
        auto order = map_order(row);
        order.items = load_order_items(*client, order.id);
        result.orders.push_back(std::move(order));
    }
    return result;
}

domain::orders::Order MysqlOrderRepository::update_status(std::uint64_t order_id,
                                                          domain::orders::OrderStatus expected_status,
                                                          domain::orders::OrderStatus new_status) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto rows = transaction->execSqlSync("SELECT status FROM orders WHERE id = ? FOR UPDATE",
                                                   static_cast<unsigned long long>(order_id));
        if (rows.empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Order not found.");
        }
        const auto current_status = domain::orders::parse_order_status(rows[0]["status"].as<std::string>());
        if (!current_status.has_value() || *current_status != expected_status) {
            throw core::AppError(core::ErrorCode::conflict, "Order status has changed. Please refresh and try again.");
        }
        transaction->execSqlSync("UPDATE orders SET status = ? WHERE id = ?",
                                 std::string{domain::orders::to_string(new_status)},
                                 static_cast<unsigned long long>(order_id));
        const auto updated = load_order(*transaction, order_id, std::nullopt);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated order");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::orders::Order MysqlOrderRepository::cancel(std::uint64_t order_id, std::optional<std::uint64_t> user_id,
                                                   domain::orders::OrderStatus expected_status) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        std::optional<drogon::orm::Result> order_rows;
        if (user_id.has_value()) {
            order_rows.emplace(transaction->execSqlSync(
                "SELECT status FROM orders WHERE id = ? AND user_id = ? FOR UPDATE",
                static_cast<unsigned long long>(order_id), static_cast<unsigned long long>(*user_id)));
        } else {
            order_rows.emplace(transaction->execSqlSync("SELECT status FROM orders WHERE id = ? FOR UPDATE",
                                                        static_cast<unsigned long long>(order_id)));
        }
        if (order_rows->empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Order not found.");
        }
        const auto current_status = domain::orders::parse_order_status((*order_rows)[0]["status"].as<std::string>());
        if (!current_status.has_value() || *current_status != expected_status) {
            throw core::AppError(core::ErrorCode::conflict, "Order status has changed. Please refresh and try again.");
        }
        if (current_status == domain::orders::OrderStatus::cancelled) {
            throw core::AppError(core::ErrorCode::conflict, "Order is already cancelled.");
        }

        const auto item_rows = transaction->execSqlSync(
            "SELECT product_id, quantity FROM order_items WHERE order_id = ? ORDER BY id ASC FOR UPDATE",
            static_cast<unsigned long long>(order_id));
        for (const auto& row : item_rows) {
            const auto product_id = static_cast<std::uint64_t>(row["product_id"].as<unsigned long long>());
            const auto quantity = static_cast<std::uint32_t>(row["quantity"].as<unsigned long long>());
            const auto inventory_rows = transaction->execSqlSync(
                "SELECT quantity_reserved FROM inventory_items WHERE product_id = ? FOR UPDATE",
                static_cast<unsigned long long>(product_id));
            if (inventory_rows.empty()) {
                throw core::AppError(core::ErrorCode::conflict, "Insufficient reserved stock.");
            }
            const auto reserved =
                static_cast<std::uint64_t>(inventory_rows[0]["quantity_reserved"].as<unsigned long long>());
            if (reserved < quantity) {
                throw core::AppError(core::ErrorCode::conflict, "Insufficient reserved stock.");
            }
            transaction->execSqlSync(
                "UPDATE inventory_items SET quantity_reserved = quantity_reserved - ? WHERE product_id = ?",
                static_cast<unsigned long long>(quantity), static_cast<unsigned long long>(product_id));
        }

        transaction->execSqlSync("UPDATE orders SET status = ?, cancelled_at = CURRENT_TIMESTAMP WHERE id = ?",
                                 std::string{domain::orders::to_string(domain::orders::OrderStatus::cancelled)},
                                 static_cast<unsigned long long>(order_id));
        const auto cancelled = load_order(*transaction, order_id, std::nullopt);
        if (!cancelled.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the cancelled order");
        }
        return *cancelled;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

}
