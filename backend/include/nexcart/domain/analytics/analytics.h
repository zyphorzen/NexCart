#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/payments/payment.h"

namespace nexcart::domain::analytics {

inline constexpr std::size_t top_product_limit = 5;

struct SalesOverview {
    std::uint64_t total_orders{0};
    std::uint64_t total_items_sold{0};
    std::uint64_t total_customers{0};
    std::string gross_sales{"0.00"};
    std::string average_order_value{"0.00"};
};

struct RevenueOverview {
    std::uint64_t paid_payment_count{0};
    std::string paid_revenue{"0.00"};
    std::string pending_revenue{"0.00"};
    std::string refunded_amount{"0.00"};
};

struct OrderStatusSummary {
    orders::OrderStatus status{orders::OrderStatus::pending};
    std::uint64_t order_count{0};
    std::string total_amount{"0.00"};
};

struct PaymentStatusSummary {
    payments::PaymentStatus status{payments::PaymentStatus::pending};
    std::uint64_t payment_count{0};
    std::string total_amount{"0.00"};
};

struct ProductPerformance {
    std::uint64_t product_id{0};
    std::string product_name;
    std::string product_sku;
    std::uint64_t units_sold{0};
    std::string revenue{"0.00"};
};

struct InventoryStatistics {
    std::uint64_t total_products{0};
    std::uint64_t active_products{0};
    std::uint64_t total_on_hand{0};
    std::uint64_t total_reserved{0};
    std::uint64_t total_available{0};
    std::uint64_t low_stock_products{0};
    std::uint64_t out_of_stock_products{0};
    std::string inventory_value{"0.00"};
};

struct AnalyticsReport {
    SalesOverview sales_overview;
    RevenueOverview revenue;
    std::vector<OrderStatusSummary> order_statistics;
    std::vector<PaymentStatusSummary> payment_statistics;
    std::vector<ProductPerformance> product_performance;
    InventoryStatistics inventory_statistics;
};

}
