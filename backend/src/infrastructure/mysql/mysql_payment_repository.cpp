#include "nexcart/infrastructure/mysql/mysql_payment_repository.h"

#include <cstddef>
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
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_query.h"
#include "nexcart/domain/payments/payment_repository.h"

namespace nexcart::infrastructure::mysql {
namespace {

constexpr int duplicate_entry_error_code = 1062;
constexpr const char* payment_select_columns =
    "SELECT id, order_id, user_id, provider, provider_reference, idempotency_key, status, amount, currency, "
    "failure_reason, paid_at, created_at, updated_at FROM payments ";
constexpr const char* payment_filter_clause =
    "WHERE (? = '' OR status = ?) AND (? = 0 OR order_id = ?) AND (? = 0 OR user_id = ?) "
    "AND (? = '' OR provider = ?) ";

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

domain::payments::Payment map_payment(const drogon::orm::Row& row) {
    domain::payments::Payment payment;
    payment.id = static_cast<std::uint64_t>(row["id"].as<unsigned long long>());
    payment.order_id = static_cast<std::uint64_t>(row["order_id"].as<unsigned long long>());
    payment.user_id = static_cast<std::uint64_t>(row["user_id"].as<unsigned long long>());
    payment.provider = row["provider"].as<std::string>();
    payment.provider_reference = row["provider_reference"].as<std::string>();
    payment.idempotency_key = row["idempotency_key"].as<std::string>();
    const auto status = domain::payments::parse_payment_status(row["status"].as<std::string>());
    if (!status.has_value()) {
        throw core::AppError(core::ErrorCode::internal_error);
    }
    payment.status = *status;
    payment.amount = row["amount"].as<std::string>();
    payment.currency = row["currency"].as<std::string>();
    if (!row["failure_reason"].isNull()) {
        payment.failure_reason = row["failure_reason"].as<std::string>();
    }
    if (!row["paid_at"].isNull()) {
        payment.paid_at = row["paid_at"].as<std::string>();
    }
    payment.created_at = row["created_at"].as<std::string>();
    payment.updated_at = row["updated_at"].as<std::string>();
    return payment;
}

std::optional<domain::payments::Payment> load_payment(drogon::orm::DbClient& client, std::uint64_t payment_id,
                                                      std::optional<std::uint64_t> user_id) {
    std::optional<drogon::orm::Result> rows;
    if (user_id.has_value()) {
        rows.emplace(client.execSqlSync(std::string{payment_select_columns} + "WHERE id = ? AND user_id = ? LIMIT 1",
                                        static_cast<unsigned long long>(payment_id),
                                        static_cast<unsigned long long>(*user_id)));
    } else {
        rows.emplace(client.execSqlSync(std::string{payment_select_columns} + "WHERE id = ? LIMIT 1",
                                        static_cast<unsigned long long>(payment_id)));
    }
    if (rows->empty()) {
        return std::nullopt;
    }
    return map_payment((*rows)[0]);
}

std::optional<domain::payments::Payment> load_payment_by_idempotency_key(drogon::orm::DbClient& client,
                                                                         std::uint64_t user_id,
                                                                         const std::string& idempotency_key) {
    const auto rows =
        client.execSqlSync(std::string{payment_select_columns} + "WHERE user_id = ? AND idempotency_key = ? LIMIT 1",
                           static_cast<unsigned long long>(user_id), idempotency_key);
    if (rows.empty()) {
        return std::nullopt;
    }
    return map_payment(rows[0]);
}

const char* sort_column_for(domain::payments::PaymentSortField field) {
    switch (field) {
    case domain::payments::PaymentSortField::created_at:
        return "created_at";
    case domain::payments::PaymentSortField::updated_at:
        return "updated_at";
    case domain::payments::PaymentSortField::amount:
        return "amount";
    }
    return "created_at";
}

}

MysqlPaymentRepository::MysqlPaymentRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

domain::payments::PaymentCreationResult
MysqlPaymentRepository::create_idempotent(const domain::payments::PaymentDraft& draft) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto order_rows =
            transaction->execSqlSync("SELECT user_id, status, total_amount FROM orders WHERE id = ? FOR UPDATE",
                                     static_cast<unsigned long long>(draft.order_id));
        if (order_rows.empty() ||
            static_cast<std::uint64_t>(order_rows[0]["user_id"].as<unsigned long long>()) != draft.user_id) {
            throw core::AppError(core::ErrorCode::not_found, "Order not found.");
        }
        const auto order_status = domain::orders::parse_order_status(order_rows[0]["status"].as<std::string>());
        if (!order_status.has_value() || *order_status != domain::orders::OrderStatus::pending) {
            throw core::AppError(core::ErrorCode::conflict, "Order is not payable.");
        }
        if (order_rows[0]["total_amount"].as<std::string>() != draft.amount) {
            throw core::AppError(core::ErrorCode::conflict, "Order total has changed.");
        }

        const auto existing_key_rows = transaction->execSqlSync(
            std::string{payment_select_columns} + "WHERE user_id = ? AND idempotency_key = ? LIMIT 1 FOR UPDATE",
            static_cast<unsigned long long>(draft.user_id), draft.idempotency_key);
        if (!existing_key_rows.empty()) {
            const auto existing = map_payment(existing_key_rows[0]);
            if (existing.order_id != draft.order_id) {
                throw core::AppError(core::ErrorCode::conflict,
                                     "Idempotency key was already used for a different order.");
            }
            return domain::payments::PaymentCreationResult{existing, false};
        }

        const auto active_rows = transaction->execSqlSync(
            "SELECT id FROM payments WHERE order_id = ? AND status IN ('pending', 'paid') FOR UPDATE",
            static_cast<unsigned long long>(draft.order_id));
        if (!active_rows.empty()) {
            throw core::AppError(core::ErrorCode::conflict, "Order already has an active payment.");
        }

        const auto insert_result = transaction->execSqlSync(
            "INSERT INTO payments (order_id, user_id, provider, provider_reference, idempotency_key, status, amount, "
            "currency) VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
            static_cast<unsigned long long>(draft.order_id), static_cast<unsigned long long>(draft.user_id),
            draft.provider, draft.provider_reference, draft.idempotency_key,
            std::string{domain::payments::to_string(domain::payments::PaymentStatus::pending)}, draft.amount,
            draft.currency);
        const auto payment_id = static_cast<std::uint64_t>(insert_result.insertId());
        const auto created = load_payment(*transaction, payment_id, std::nullopt);
        if (!created.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the created payment");
        }
        return domain::payments::PaymentCreationResult{*created, true};
    } catch (const drogon::orm::DrogonDbException& error) {
        transaction->rollback();
        const auto* sql_error = dynamic_cast<const drogon::orm::SqlError*>(&error.base());
        if (sql_error != nullptr && sql_error->errcode() == duplicate_entry_error_code) {
            const auto existing = load_payment_by_idempotency_key(*client, draft.user_id, draft.idempotency_key);
            if (existing.has_value()) {
                if (existing->order_id != draft.order_id) {
                    throw core::AppError(core::ErrorCode::conflict,
                                         "Idempotency key was already used for a different order.");
                }
                return domain::payments::PaymentCreationResult{*existing, false};
            }
        }
        throw;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

std::optional<domain::payments::Payment> MysqlPaymentRepository::find_by_id(std::uint64_t payment_id) {
    const auto client = require_client(client_provider_);
    return load_payment(*client, payment_id, std::nullopt);
}

std::optional<domain::payments::Payment> MysqlPaymentRepository::find_by_id_for_user(std::uint64_t payment_id,
                                                                                     std::uint64_t user_id) {
    const auto client = require_client(client_provider_);
    return load_payment(*client, payment_id, std::optional<std::uint64_t>{user_id});
}

std::optional<domain::payments::Payment>
MysqlPaymentRepository::find_by_idempotency_key(std::uint64_t user_id, std::string_view idempotency_key) {
    const auto client = require_client(client_provider_);
    return load_payment_by_idempotency_key(*client, user_id, std::string{idempotency_key});
}

domain::payments::PaymentListResult MysqlPaymentRepository::list(const domain::payments::PaymentListQuery& query) {
    const auto client = require_client(client_provider_);
    const std::string status_filter =
        query.status.has_value() ? std::string{domain::payments::to_string(*query.status)} : std::string{};
    const std::uint64_t order_filter = query.order_id.value_or(0U);
    const std::uint64_t user_filter = query.user_id.value_or(0U);
    const std::string provider_filter = query.provider.value_or("");

    const auto count_rows =
        client->execSqlSync(std::string{"SELECT COUNT(*) AS total_items FROM payments "} + payment_filter_clause,
                            status_filter, status_filter, static_cast<unsigned long long>(order_filter),
                            static_cast<unsigned long long>(order_filter), static_cast<unsigned long long>(user_filter),
                            static_cast<unsigned long long>(user_filter), provider_filter, provider_filter);
    domain::payments::PaymentListResult result;
    result.total_items = static_cast<std::uint64_t>(count_rows[0]["total_items"].as<unsigned long long>());
    if (result.total_items == 0U) {
        return result;
    }

    const char* sort_column = sort_column_for(query.sort_by);
    const char* direction = query.sort_order == domain::payments::PaymentSortOrder::ascending ? "ASC" : "DESC";
    const std::size_t offset = (query.page - 1U) * query.per_page;
    const auto rows =
        client->execSqlSync(std::string{payment_select_columns} + payment_filter_clause + "ORDER BY " + sort_column +
                                " " + direction + ", id " + direction + " LIMIT ? OFFSET ?",
                            status_filter, status_filter, static_cast<unsigned long long>(order_filter),
                            static_cast<unsigned long long>(order_filter), static_cast<unsigned long long>(user_filter),
                            static_cast<unsigned long long>(user_filter), provider_filter, provider_filter,
                            static_cast<unsigned long long>(query.per_page), static_cast<unsigned long long>(offset));
    result.payments.reserve(rows.size());
    for (const auto& row : rows) {
        result.payments.push_back(map_payment(row));
    }
    return result;
}

domain::payments::Payment MysqlPaymentRepository::update_status(std::uint64_t payment_id,
                                                                domain::payments::PaymentStatus expected_status,
                                                                domain::payments::PaymentStatus new_status,
                                                                std::optional<std::string> failure_reason) {
    const auto client = require_client(client_provider_);
    auto transaction = begin_transaction(client);
    try {
        const auto rows = transaction->execSqlSync("SELECT status FROM payments WHERE id = ? FOR UPDATE",
                                                   static_cast<unsigned long long>(payment_id));
        if (rows.empty()) {
            throw core::AppError(core::ErrorCode::not_found, "Payment not found.");
        }
        const auto current_status = domain::payments::parse_payment_status(rows[0]["status"].as<std::string>());
        if (!current_status.has_value() || *current_status != expected_status) {
            throw core::AppError(core::ErrorCode::conflict,
                                 "Payment status has changed. Please refresh and try again.");
        }
        if (!domain::payments::can_transition(*current_status, new_status)) {
            throw core::AppError(core::ErrorCode::conflict, "Invalid payment status transition.");
        }

        switch (new_status) {
        case domain::payments::PaymentStatus::paid:
            transaction->execSqlSync(
                "UPDATE payments SET status = ?, failure_reason = NULL, paid_at = CURRENT_TIMESTAMP WHERE id = ?",
                std::string{domain::payments::to_string(new_status)}, static_cast<unsigned long long>(payment_id));
            break;
        case domain::payments::PaymentStatus::failed:
            transaction->execSqlSync("UPDATE payments SET status = ?, failure_reason = ? WHERE id = ?",
                                     std::string{domain::payments::to_string(new_status)}, failure_reason,
                                     static_cast<unsigned long long>(payment_id));
            break;
        case domain::payments::PaymentStatus::pending:
        case domain::payments::PaymentStatus::cancelled:
        case domain::payments::PaymentStatus::refunded:
            transaction->execSqlSync("UPDATE payments SET status = ?, failure_reason = NULL WHERE id = ?",
                                     std::string{domain::payments::to_string(new_status)},
                                     static_cast<unsigned long long>(payment_id));
            break;
        }

        const auto updated = load_payment(*transaction, payment_id, std::nullopt);
        if (!updated.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error, "Failed to load the updated payment");
        }
        return *updated;
    } catch (...) {
        transaction->rollback();
        throw;
    }
}

}
