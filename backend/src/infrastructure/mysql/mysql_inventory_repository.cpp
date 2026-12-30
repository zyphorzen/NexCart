#include "nexcart/infrastructure/mysql/mysql_inventory_repository.h"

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

constexpr std::uint32_t maximum_quantity = 1000000000U;
constexpr const char* inventory_select_columns =
    "SELECT id, product_id, quantity_on_hand, quantity_reserved, low_stock_threshold, created_at, updated_at "
    "FROM inventory_items ";
constexpr const char* inventory_filter_clause =
    "WHERE (? = 0 OR product_id = ?) "
    "AND (? < 0 OR (? = 1 AND quantity_on_hand - quantity_reserved <= low_stock_threshold) "
    "OR (? = 0 AND quantity_on_hand - quantity_reserved > low_stock_threshold)) ";
constexpr const char* adjustment_select_columns =
    "SELECT id, product_id, delta, quantity_before, quantity_after, reason, created_at "
    "FROM inventory_adjustments ";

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

domain::inventory::InventoryItem map_item(const drogon::orm::Row& row) {
    domain::inventory::InventoryItem item;
    item.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    item.product_id = static_cast<std::uint64_t>(row["product_id"].as<unsigned long long>());
    item.quantity_on_hand = static_cast<std::uint32_t>(row["quantity_on_hand"].as<unsigned long long>());
    item.quantity_reserved = static_cast<std::uint32_t>(row["quantity_reserved"].as<unsigned long long>());
    item.low_stock_threshold = static_cast<std::uint32_t>(row["low_stock_threshold"].as<unsigned long long>());
    item.created_at = row["created_at"].as<std::string>();
    item.updated_at = row["updated_at"].as<std::string>();
    return item;
}

domain::inventory::InventoryAdjustment map_adjustment(const drogon::orm::Row& row) {
    domain::inventory::InventoryAdjustment adjustment;
    adjustment.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    adjustment.product_id = static_cast<std::uint64_t>(row["product_id"].as<unsigned long long>());
    adjustment.delta = static_cast<std::int64_t>(row["delta"].as<long long>());
    adjustment.quantity_before = static_cast<std::uint32_t>(row["quantity_before"].as<unsigned long long>());
    adjustment.quantity_after = static_cast<std::uint32_t>(row["quantity_after"].as<unsigned long long>());
    if (!row["reason"].isNull()) {
        adjustment.reason = row["reason"].as<std::string>();
    }
    adjustment.created_at = row["created_at"].as<std::string>();
    return adjustment;
}

std::optional<domain::inventory::InventoryItem> load_item(drogon::orm::DbClient& client, std::uint64_t product_id) {
    const auto rows = client.execSqlSync(std::string{inventory_select_columns} + "WHERE product_id = ? LIMIT 1",
                                         static_cast<unsigned long long>(product_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_item(rows[0]);
}

std::optional<domain::inventory::InventoryAdjustment> load_adjustment(drogon::orm::DbClient& client,
                                                                      std::uint64_t adjustment_id) {
    const auto rows = client.execSqlSync(std::string{adjustment_select_columns} + "WHERE id = ? LIMIT 1",
                                         static_cast<unsigned long long>(adjustment_id));
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_adjustment(rows[0]);
}

void ensure_item_row(drogon::orm::DbClient& client, std::uint64_t product_id) {
    client.execSqlSync("INSERT IGNORE INTO inventory_items (product_id) VALUES (?)",
                       static_cast<unsigned long long>(product_id));
}

domain::inventory::InventoryItem lock_item(drogon::orm::DbClient& client, std::uint64_t product_id) {
    ensure_item_row(client, product_id);
    const auto rows = client.execSqlSync(std::string{inventory_select_columns} + "WHERE product_id = ? FOR UPDATE",
                                         static_cast<unsigned long long>(product_id));
    if (rows.empty()) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
    return map_item(rows[0]);
}

const char* sort_column_for(domain::inventory::InventorySortField field) {
    switch (field) {
    case domain::inventory::InventorySortField::product_id:
        return "product_id";
    case domain::inventory::InventorySortField::quantity_on_hand:
        return "quantity_on_hand";
    case domain::inventory::InventorySortField::quantity_available:
        return "(quantity_on_hand - quantity_reserved)";
    case domain::inventory::InventorySortField::updated_at:
        return "updated_at";
    }
    return "updated_at";
}

}

MysqlInventoryRepository::MysqlInventoryRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

std::optional<domain::inventory::InventoryItem> MysqlInventoryRepository::find_by_product_id(std::uint64_t product_id) {
    const auto client = require_client(client_provider_);
    return load_item(*client, product_id);
}

domain::inventory::InventoryItem MysqlInventoryRepository::find_or_create_by_product_id(std::uint64_t product_id) {
    const auto client = require_client(client_provider_);
    ensure_item_row(*client, product_id);
    const auto item = load_item(*client, product_id);
    if (!item.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
    return *item;
}

domain::inventory::InventoryListResult
MysqlInventoryRepository::list(const domain::inventory::InventoryListQuery& query) {
    const auto client = require_client(client_provider_);
    const std::uint64_t product_filter = query.product_id.value_or(0U);
    const int low_stock_filter = query.low_stock.has_value() ? (*query.low_stock ? 1 : 0) : -1;

    const auto count_rows = client->execSqlSync(
        std::string{"SELECT COUNT(*) AS total_items FROM inventory_items "} + inventory_filter_clause,
        static_cast<unsigned long long>(product_filter), static_cast<unsigned long long>(product_filter),
        low_stock_filter, low_stock_filter, low_stock_filter);
    domain::inventory::InventoryListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const char* sort_column = sort_column_for(query.sort_by);
    const char* direction = query.sort_order == domain::inventory::InventorySortOrder::ascending ? "ASC" : "DESC";
    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows = client->execSqlSync(
        std::string{inventory_select_columns} + inventory_filter_clause + "ORDER BY " + sort_column + " " + direction +
            ", id " + direction + " LIMIT ? OFFSET ?",
        static_cast<unsigned long long>(product_filter), static_cast<unsigned long long>(product_filter),
        low_stock_filter, low_stock_filter, low_stock_filter, static_cast<unsigned long long>(query.per_page),
        static_cast<unsigned long long>(offset));

    result.items.reserve(rows.size());
    for (const auto& row : rows) {
        result.items.push_back(map_item(row));
    }
    return result;
}

domain::inventory::InventoryItem MysqlInventoryRepository::update_low_stock_threshold(std::uint64_t product_id,
                                                                                      std::uint32_t threshold) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        [[maybe_unused]] const auto locked = lock_item(*transaction, product_id);
        transaction->execSqlSync("UPDATE inventory_items SET low_stock_threshold = ? WHERE product_id = ?",
                                 static_cast<unsigned long long>(threshold),
                                 static_cast<unsigned long long>(product_id));
        const auto updated = load_item(*transaction, product_id);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated inventory item");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::inventory::InventoryAdjustment MysqlInventoryRepository::adjust(std::uint64_t product_id, std::int64_t delta,
                                                                        const std::optional<std::string>& reason) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto item = lock_item(*transaction, product_id);
        const std::int64_t after = static_cast<std::int64_t>(item.quantity_on_hand) + delta;
        if (after < static_cast<std::int64_t>(item.quantity_reserved)) {
            throw core::AppError(core::ErrorCode::conflict, "Insufficient available stock.");
        }
        if (after > static_cast<std::int64_t>(maximum_quantity)) {
            throw core::AppError(
                core::ErrorCode::validation_failed,
                std::vector<core::ErrorDetail>{{"delta", "must not cause quantity_on_hand to exceed 1000000000"}});
        }

        const auto quantity_after = static_cast<std::uint32_t>(after);
        transaction->execSqlSync("UPDATE inventory_items SET quantity_on_hand = ? WHERE product_id = ?",
                                 static_cast<unsigned long long>(quantity_after),
                                 static_cast<unsigned long long>(product_id));
        const auto insert_result = transaction->execSqlSync(
            "INSERT INTO inventory_adjustments (product_id, delta, quantity_before, quantity_after, reason) "
            "VALUES (?, ?, ?, ?, ?)",
            static_cast<unsigned long long>(product_id), static_cast<long long>(delta),
            static_cast<unsigned long long>(item.quantity_on_hand), static_cast<unsigned long long>(quantity_after),
            reason);
        const auto adjustment = load_adjustment(*transaction, static_cast<std::uint64_t>(insert_result.insertId()));
        if (!adjustment.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created inventory adjustment");
        }
        return *adjustment;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::inventory::InventoryAdjustmentListResult
MysqlInventoryRepository::list_adjustments(std::uint64_t product_id,
                                           const domain::inventory::InventoryAdjustmentListQuery& query) {
    const auto client = require_client(client_provider_);
    const auto count_rows =
        client->execSqlSync("SELECT COUNT(*) AS total_items FROM inventory_adjustments WHERE product_id = ?",
                            static_cast<unsigned long long>(product_id));
    domain::inventory::InventoryAdjustmentListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows =
        client->execSqlSync(std::string{adjustment_select_columns} +
                                "WHERE product_id = ? ORDER BY created_at DESC, id DESC LIMIT ? OFFSET ?",
                            static_cast<unsigned long long>(product_id),
                            static_cast<unsigned long long>(query.per_page), static_cast<unsigned long long>(offset));
    result.adjustments.reserve(rows.size());
    for (const auto& row : rows) {
        result.adjustments.push_back(map_adjustment(row));
    }
    return result;
}

domain::inventory::InventoryItem MysqlInventoryRepository::reserve(std::uint64_t product_id, std::uint32_t quantity) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto item = lock_item(*transaction, product_id);
        if (domain::inventory::quantity_available(item) < quantity) {
            throw core::AppError(core::ErrorCode::conflict, "Insufficient stock.");
        }
        const auto reserved = item.quantity_reserved + quantity;
        transaction->execSqlSync("UPDATE inventory_items SET quantity_reserved = ? WHERE product_id = ?",
                                 static_cast<unsigned long long>(reserved),
                                 static_cast<unsigned long long>(product_id));
        const auto updated = load_item(*transaction, product_id);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated inventory item");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::inventory::InventoryItem MysqlInventoryRepository::release(std::uint64_t product_id, std::uint32_t quantity) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto item = lock_item(*transaction, product_id);
        if (item.quantity_reserved < quantity) {
            throw core::AppError(core::ErrorCode::conflict, "Insufficient reserved stock.");
        }
        const auto reserved = item.quantity_reserved - quantity;
        transaction->execSqlSync("UPDATE inventory_items SET quantity_reserved = ? WHERE product_id = ?",
                                 static_cast<unsigned long long>(reserved),
                                 static_cast<unsigned long long>(product_id));
        const auto updated = load_item(*transaction, product_id);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated inventory item");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

domain::inventory::InventoryItem MysqlInventoryRepository::commit_reserved(std::uint64_t product_id,
                                                                           std::uint32_t quantity) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto item = lock_item(*transaction, product_id);
        if (item.quantity_reserved < quantity) {
            throw core::AppError(core::ErrorCode::conflict, "Insufficient reserved stock.");
        }
        const auto on_hand = item.quantity_on_hand - quantity;
        const auto reserved = item.quantity_reserved - quantity;
        transaction->execSqlSync(
            "UPDATE inventory_items SET quantity_on_hand = ?, quantity_reserved = ? WHERE product_id = ?",
            static_cast<unsigned long long>(on_hand), static_cast<unsigned long long>(reserved),
            static_cast<unsigned long long>(product_id));
        const auto updated = load_item(*transaction, product_id);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated inventory item");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

}
