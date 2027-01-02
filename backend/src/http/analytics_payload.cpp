#include "nexcart/http/analytics_payload.h"

#include <string>
#include <utility>
#include <vector>

#include <json/json.h>

#include "nexcart/domain/analytics/analytics.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/payments/payment.h"

namespace nexcart::http {
namespace {

Json::Value sales_overview_to_json(const domain::analytics::SalesOverview& overview) {
    Json::Value data{Json::objectValue};
    data["total_orders"] = static_cast<Json::UInt64>(overview.total_orders);
    data["total_items_sold"] = static_cast<Json::UInt64>(overview.total_items_sold);
    data["total_customers"] = static_cast<Json::UInt64>(overview.total_customers);
    data["gross_sales"] = overview.gross_sales;
    data["average_order_value"] = overview.average_order_value;
    return data;
}

Json::Value revenue_overview_to_json(const domain::analytics::RevenueOverview& overview) {
    Json::Value data{Json::objectValue};
    data["paid_payment_count"] = static_cast<Json::UInt64>(overview.paid_payment_count);
    data["paid_revenue"] = overview.paid_revenue;
    data["pending_revenue"] = overview.pending_revenue;
    data["refunded_amount"] = overview.refunded_amount;
    return data;
}

Json::Value order_statistics_to_json(const std::vector<domain::analytics::OrderStatusSummary>& statistics) {
    Json::Value data{Json::arrayValue};
    for (const auto& entry : statistics) {
        Json::Value item{Json::objectValue};
        item["status"] = std::string{domain::orders::to_string(entry.status)};
        item["order_count"] = static_cast<Json::UInt64>(entry.order_count);
        item["total_amount"] = entry.total_amount;
        data.append(std::move(item));
    }
    return data;
}

Json::Value payment_statistics_to_json(const std::vector<domain::analytics::PaymentStatusSummary>& statistics) {
    Json::Value data{Json::arrayValue};
    for (const auto& entry : statistics) {
        Json::Value item{Json::objectValue};
        item["status"] = std::string{domain::payments::to_string(entry.status)};
        item["payment_count"] = static_cast<Json::UInt64>(entry.payment_count);
        item["total_amount"] = entry.total_amount;
        data.append(std::move(item));
    }
    return data;
}

Json::Value product_performance_to_json(const std::vector<domain::analytics::ProductPerformance>& products) {
    Json::Value data{Json::arrayValue};
    for (const auto& product : products) {
        Json::Value item{Json::objectValue};
        item["product_id"] = static_cast<Json::UInt64>(product.product_id);
        item["product_name"] = product.product_name;
        item["product_sku"] = product.product_sku;
        item["units_sold"] = static_cast<Json::UInt64>(product.units_sold);
        item["revenue"] = product.revenue;
        data.append(std::move(item));
    }
    return data;
}

Json::Value inventory_statistics_to_json(const domain::analytics::InventoryStatistics& statistics) {
    Json::Value data{Json::objectValue};
    data["total_products"] = static_cast<Json::UInt64>(statistics.total_products);
    data["active_products"] = static_cast<Json::UInt64>(statistics.active_products);
    data["total_on_hand"] = static_cast<Json::UInt64>(statistics.total_on_hand);
    data["total_reserved"] = static_cast<Json::UInt64>(statistics.total_reserved);
    data["total_available"] = static_cast<Json::UInt64>(statistics.total_available);
    data["low_stock_products"] = static_cast<Json::UInt64>(statistics.low_stock_products);
    data["out_of_stock_products"] = static_cast<Json::UInt64>(statistics.out_of_stock_products);
    data["inventory_value"] = statistics.inventory_value;
    return data;
}
}

Json::Value analytics_report_to_json(const domain::analytics::AnalyticsReport& report) {
    Json::Value data{Json::objectValue};
    data["sales_overview"] = sales_overview_to_json(report.sales_overview);
    data["revenue"] = revenue_overview_to_json(report.revenue);
    data["order_statistics"] = order_statistics_to_json(report.order_statistics);
    data["payment_statistics"] = payment_statistics_to_json(report.payment_statistics);
    data["product_performance"] = product_performance_to_json(report.product_performance);
    data["inventory_statistics"] = inventory_statistics_to_json(report.inventory_statistics);
    return data;
}

}
