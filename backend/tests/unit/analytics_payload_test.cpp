#include <gtest/gtest.h>

#include <string>

#include <json/json.h>

#include "nexcart/domain/analytics/analytics.h"
#include "nexcart/http/analytics_payload.h"

namespace {

using nexcart::domain::analytics::AnalyticsReport;
using nexcart::domain::analytics::OrderStatusSummary;
using nexcart::domain::analytics::PaymentStatusSummary;
using nexcart::domain::analytics::ProductPerformance;
using nexcart::http::analytics_report_to_json;

AnalyticsReport sample_report() {
    AnalyticsReport report;
    report.sales_overview.total_orders = 12;
    report.sales_overview.total_items_sold = 25;
    report.sales_overview.total_customers = 8;
    report.sales_overview.gross_sales = "1234.56";
    report.sales_overview.average_order_value = "102.88";
    report.revenue.paid_payment_count = 6;
    report.revenue.paid_revenue = "900.00";
    report.revenue.pending_revenue = "120.00";
    report.revenue.refunded_amount = "40.00";
    report.order_statistics.push_back(OrderStatusSummary{nexcart::domain::orders::OrderStatus::pending, 3, "120.00"});
    report.order_statistics.push_back(OrderStatusSummary{nexcart::domain::orders::OrderStatus::delivered, 5, "900.00"});
    report.payment_statistics.push_back(
        PaymentStatusSummary{nexcart::domain::payments::PaymentStatus::paid, 6, "900.00"});
    report.payment_statistics.push_back(
        PaymentStatusSummary{nexcart::domain::payments::PaymentStatus::failed, 1, "45.00"});
    report.product_performance.push_back(ProductPerformance{7, "Aurora Headphones", "AUR-001", 4, "519.96"});
    report.inventory_statistics.total_products = 10;
    report.inventory_statistics.active_products = 8;
    report.inventory_statistics.total_on_hand = 100;
    report.inventory_statistics.total_reserved = 10;
    report.inventory_statistics.total_available = 90;
    report.inventory_statistics.low_stock_products = 2;
    report.inventory_statistics.out_of_stock_products = 1;
    report.inventory_statistics.inventory_value = "450.50";
    return report;
}

TEST(AnalyticsPayloadTest, SerializesSalesRevenueAndInventoryStatistics) {
    const Json::Value json = analytics_report_to_json(sample_report());
    const Json::Value& sales = json["sales_overview"];
    EXPECT_EQ(sales["total_orders"].asUInt64(), 12U);
    EXPECT_EQ(sales["total_items_sold"].asUInt64(), 25U);
    EXPECT_EQ(sales["total_customers"].asUInt64(), 8U);
    EXPECT_EQ(sales["gross_sales"].asString(), "1234.56");
    EXPECT_EQ(sales["average_order_value"].asString(), "102.88");

    const Json::Value& revenue = json["revenue"];
    EXPECT_EQ(revenue["paid_payment_count"].asUInt64(), 6U);
    EXPECT_EQ(revenue["paid_revenue"].asString(), "900.00");
    EXPECT_EQ(revenue["pending_revenue"].asString(), "120.00");
    EXPECT_EQ(revenue["refunded_amount"].asString(), "40.00");

    const Json::Value& inventory = json["inventory_statistics"];
    EXPECT_EQ(inventory["total_products"].asUInt64(), 10U);
    EXPECT_EQ(inventory["active_products"].asUInt64(), 8U);
    EXPECT_EQ(inventory["total_on_hand"].asUInt64(), 100U);
    EXPECT_EQ(inventory["total_reserved"].asUInt64(), 10U);
    EXPECT_EQ(inventory["total_available"].asUInt64(), 90U);
    EXPECT_EQ(inventory["low_stock_products"].asUInt64(), 2U);
    EXPECT_EQ(inventory["out_of_stock_products"].asUInt64(), 1U);
    EXPECT_EQ(inventory["inventory_value"].asString(), "450.50");
}

TEST(AnalyticsPayloadTest, SerializesOrderPaymentAndProductBreakdowns) {
    const Json::Value json = analytics_report_to_json(sample_report());
    const Json::Value& orders = json["order_statistics"];
    ASSERT_EQ(orders.size(), 2U);
    EXPECT_EQ(orders[0]["status"].asString(), "pending");
    EXPECT_EQ(orders[0]["order_count"].asUInt64(), 3U);
    EXPECT_EQ(orders[0]["total_amount"].asString(), "120.00");
    EXPECT_EQ(orders[1]["status"].asString(), "delivered");

    const Json::Value& payments = json["payment_statistics"];
    ASSERT_EQ(payments.size(), 2U);
    EXPECT_EQ(payments[0]["status"].asString(), "paid");
    EXPECT_EQ(payments[0]["payment_count"].asUInt64(), 6U);
    EXPECT_EQ(payments[0]["total_amount"].asString(), "900.00");
    EXPECT_EQ(payments[1]["status"].asString(), "failed");

    const Json::Value& products = json["product_performance"];
    ASSERT_EQ(products.size(), 1U);
    EXPECT_EQ(products[0]["product_id"].asUInt64(), 7U);
    EXPECT_EQ(products[0]["product_name"].asString(), "Aurora Headphones");
    EXPECT_EQ(products[0]["product_sku"].asString(), "AUR-001");
    EXPECT_EQ(products[0]["units_sold"].asUInt64(), 4U);
    EXPECT_EQ(products[0]["revenue"].asString(), "519.96");
}

}
