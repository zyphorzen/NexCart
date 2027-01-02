#include "nexcart/infrastructure/mysql/mysql_analytics_repository.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>

#include "nexcart/core/error.h"
#include "nexcart/core/money.h"
#include "nexcart/domain/analytics/analytics.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/payments/payment.h"

namespace nexcart::infrastructure::mysql {
namespace {

drogon::orm::DbClientPtr require_client(const database::DbClientProvider& provider) {
    auto client = provider();
    if (client == nullptr) {
        throw core::AppError(core::ErrorCode::service_unavailable);
    }
    return client;
}

std::uint64_t read_uint64(const drogon::orm::Row& row, const char* column) {
    const std::string raw = row[column].as<std::string>();
    std::uint64_t value = 0;
    const auto [ptr, error] = std::from_chars(raw.data(), raw.data() + raw.size(), value);
    if (error != std::errc{} || ptr != raw.data() + raw.size()) {
        throw core::AppError(core::ErrorCode::internal_error);
    }
    return value;
}

std::string read_money(const drogon::orm::Row& row, const char* column) {
    const std::string raw = row[column].as<std::string>();
    const auto cents = core::parse_money_cents(raw);
    if (!cents.has_value()) {
        throw core::AppError(core::ErrorCode::internal_error);
    }
    return core::format_money_cents(*cents);
}

std::vector<domain::analytics::OrderStatusSummary> initial_order_statistics() {
    constexpr std::array statuses{
        domain::orders::OrderStatus::pending,    domain::orders::OrderStatus::confirmed,
        domain::orders::OrderStatus::processing, domain::orders::OrderStatus::shipped,
        domain::orders::OrderStatus::delivered,  domain::orders::OrderStatus::cancelled,
    };
    std::vector<domain::analytics::OrderStatusSummary> statistics;
    for (const auto status : statuses) {
        statistics.push_back(domain::analytics::OrderStatusSummary{status, 0, "0.00"});
    }
    return statistics;
}

std::vector<domain::analytics::PaymentStatusSummary> initial_payment_statistics() {
    constexpr std::array statuses{
        domain::payments::PaymentStatus::pending,  domain::payments::PaymentStatus::paid,
        domain::payments::PaymentStatus::failed,   domain::payments::PaymentStatus::cancelled,
        domain::payments::PaymentStatus::refunded,
    };
    std::vector<domain::analytics::PaymentStatusSummary> statistics;
    for (const auto status : statuses) {
        statistics.push_back(domain::analytics::PaymentStatusSummary{status, 0, "0.00"});
    }
    return statistics;
}

void load_order_statistics(drogon::orm::DbClient& client, domain::analytics::AnalyticsReport& report) {
    report.order_statistics = initial_order_statistics();
    const auto rows =
        client.execSqlSync("SELECT status, COUNT(*) AS order_count, COALESCE(SUM(total_amount), 0) AS total_amount "
                           "FROM orders GROUP BY status");
    for (const auto& row : rows) {
        const auto status = domain::orders::parse_order_status(row["status"].as<std::string>());
        if (!status.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error);
        }
        for (auto& entry : report.order_statistics) {
            if (entry.status == *status) {
                entry.order_count = read_uint64(row, "order_count");
                entry.total_amount = read_money(row, "total_amount");
            }
        }
    }
}

void load_payment_statistics(drogon::orm::DbClient& client, domain::analytics::AnalyticsReport& report) {
    report.payment_statistics = initial_payment_statistics();
    const auto rows =
        client.execSqlSync("SELECT status, COUNT(*) AS payment_count, COALESCE(SUM(amount), 0) AS total_amount "
                           "FROM payments GROUP BY status");
    for (const auto& row : rows) {
        const auto status = domain::payments::parse_payment_status(row["status"].as<std::string>());
        if (!status.has_value()) {
            throw core::AppError(core::ErrorCode::internal_error);
        }
        for (auto& entry : report.payment_statistics) {
            if (entry.status == *status) {
                entry.payment_count = read_uint64(row, "payment_count");
                entry.total_amount = read_money(row, "total_amount");
            }
        }
    }
    for (const auto& entry : report.payment_statistics) {
        if (entry.status == domain::payments::PaymentStatus::paid) {
            report.revenue.paid_payment_count = entry.payment_count;
            report.revenue.paid_revenue = entry.total_amount;
        } else if (entry.status == domain::payments::PaymentStatus::pending) {
            report.revenue.pending_revenue = entry.total_amount;
        } else if (entry.status == domain::payments::PaymentStatus::refunded) {
            report.revenue.refunded_amount = entry.total_amount;
        }
    }
}

void load_sales_overview(drogon::orm::DbClient& client, domain::analytics::AnalyticsReport& report) {
    const auto order_rows = client.execSqlSync("SELECT COUNT(*) AS total_orders FROM orders");
    report.sales_overview.total_orders = read_uint64(order_rows[0], "total_orders");

    const auto sales_rows =
        client.execSqlSync("SELECT COUNT(*) AS order_count, COALESCE(SUM(total_amount), 0) AS gross_sales "
                           "FROM orders WHERE status <> 'cancelled'");
    const auto active_orders = read_uint64(sales_rows[0], "order_count");
    const std::string gross_sales = read_money(sales_rows[0], "gross_sales");
    report.sales_overview.gross_sales = gross_sales;
    const auto gross_cents = core::parse_money_cents(gross_sales);
    if (!gross_cents.has_value()) {
        throw core::AppError(core::ErrorCode::internal_error);
    }
    if (active_orders > 0U) {
        const std::uint64_t average_cents = (*gross_cents + active_orders / 2U) / active_orders;
        report.sales_overview.average_order_value = core::format_money_cents(average_cents);
    }

    const auto item_rows =
        client.execSqlSync("SELECT COALESCE(SUM(oi.quantity), 0) AS total_items_sold FROM order_items oi "
                           "INNER JOIN orders o ON o.id = oi.order_id WHERE o.status <> 'cancelled'");
    report.sales_overview.total_items_sold = read_uint64(item_rows[0], "total_items_sold");

    const auto customer_rows = client.execSqlSync("SELECT COUNT(*) AS total_customers FROM users u "
                                                  "INNER JOIN roles r ON r.id = u.role_id WHERE r.name = 'customer'");
    report.sales_overview.total_customers = read_uint64(customer_rows[0], "total_customers");
}

void load_product_performance(drogon::orm::DbClient& client, domain::analytics::AnalyticsReport& report) {
    const auto rows = client.execSqlSync("SELECT p.id AS product_id, p.name AS product_name, p.sku AS product_sku, "
                                         "SUM(oi.quantity) AS units_sold, SUM(oi.line_total) AS revenue "
                                         "FROM order_items oi INNER JOIN orders o ON o.id = oi.order_id "
                                         "INNER JOIN products p ON p.id = oi.product_id "
                                         "WHERE o.status <> 'cancelled' "
                                         "GROUP BY p.id, p.name, p.sku "
                                         "ORDER BY units_sold DESC, revenue DESC, p.id ASC LIMIT ?",
                                         static_cast<unsigned long long>(domain::analytics::top_product_limit));
    report.product_performance.reserve(rows.size());
    for (const auto& row : rows) {
        domain::analytics::ProductPerformance product;
        product.product_id = read_uint64(row, "product_id");
        product.product_name = row["product_name"].as<std::string>();
        product.product_sku = row["product_sku"].as<std::string>();
        product.units_sold = read_uint64(row, "units_sold");
        product.revenue = read_money(row, "revenue");
        report.product_performance.push_back(std::move(product));
    }
}

void load_inventory_statistics(drogon::orm::DbClient& client, domain::analytics::AnalyticsReport& report) {
    auto& inventory = report.inventory_statistics;
    const auto product_rows = client.execSqlSync(
        "SELECT COUNT(*) AS total_products, "
        "COALESCE(SUM(CASE WHEN is_active = 1 THEN 1 ELSE 0 END), 0) AS active_products FROM products");
    inventory.total_products = read_uint64(product_rows[0], "total_products");
    inventory.active_products = read_uint64(product_rows[0], "active_products");

    const auto stock_rows = client.execSqlSync(
        "SELECT COALESCE(SUM(quantity_on_hand), 0) AS total_on_hand, "
        "COALESCE(SUM(quantity_reserved), 0) AS total_reserved, "
        "COALESCE(SUM(quantity_on_hand - quantity_reserved), 0) AS total_available, "
        "COALESCE(SUM(CASE WHEN quantity_on_hand - quantity_reserved <= low_stock_threshold THEN 1 ELSE 0 END), 0) "
        "AS low_stock_products, "
        "COALESCE(SUM(CASE WHEN quantity_on_hand - quantity_reserved = 0 THEN 1 ELSE 0 END), 0) "
        "AS out_of_stock_products FROM inventory_items");
    inventory.total_on_hand = read_uint64(stock_rows[0], "total_on_hand");
    inventory.total_reserved = read_uint64(stock_rows[0], "total_reserved");
    inventory.total_available = read_uint64(stock_rows[0], "total_available");
    inventory.low_stock_products = read_uint64(stock_rows[0], "low_stock_products");
    inventory.out_of_stock_products = read_uint64(stock_rows[0], "out_of_stock_products");

    const auto value_rows = client.execSqlSync(
        "SELECT COALESCE(SUM((ii.quantity_on_hand - ii.quantity_reserved) * p.price), 0) AS inventory_value "
        "FROM inventory_items ii INNER JOIN products p ON p.id = ii.product_id");
    inventory.inventory_value = read_money(value_rows[0], "inventory_value");
}

}

MysqlAnalyticsRepository::MysqlAnalyticsRepository(database::DbClientProvider client_provider)
    : client_provider_(std::move(client_provider)) {}

domain::analytics::AnalyticsReport MysqlAnalyticsRepository::build_report() {
    const auto client = require_client(client_provider_);
    domain::analytics::AnalyticsReport report;
    load_sales_overview(*client, report);
    load_order_statistics(*client, report);
    load_payment_statistics(*client, report);
    load_product_performance(*client, report);
    load_inventory_statistics(*client, report);
    return report;
}

}
