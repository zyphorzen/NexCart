#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"
#include "nexcart/http/order_payload.h"

namespace {

using nexcart::application::orders::CheckoutInput;
using nexcart::application::orders::UpdateOrderStatusInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::orders::Order;
using nexcart::domain::orders::OrderItem;
using nexcart::domain::orders::OrderListQuery;
using nexcart::domain::orders::OrderSortField;
using nexcart::domain::orders::OrderSortOrder;
using nexcart::domain::orders::OrderStatus;
using nexcart::http::order_to_json;
using nexcart::http::parse_checkout_input;
using nexcart::http::parse_order_list_query;
using nexcart::http::parse_update_order_status_input;

Json::Value parse_json(const char* text) {
    Json::CharReaderBuilder builder;
    builder["collectComments"] = false;
    Json::Value root;
    std::string errors;
    const auto reader = std::unique_ptr<Json::CharReader>{builder.newCharReader()};
    const bool parsed = reader->parse(text, text + std::char_traits<char>::length(text), &root, &errors);
    if (!parsed) {
        throw std::runtime_error(errors);
    }
    return root;
}

drogon::HttpRequestPtr request_with_parameters(const std::vector<std::pair<std::string, std::string>>& parameters) {
    auto request = drogon::HttpRequest::newHttpRequest();
    for (const auto& [key, value] : parameters) {
        request->setParameter(key, value);
    }
    return request;
}

}

TEST(OrderPayloadTest, SerializesOrderWithShippingAddressItemsAndCancellation) {
    Order order;
    order.id = 5;
    order.user_id = 7;
    order.status = OrderStatus::confirmed;
    order.subtotal = "40.00";
    order.total_amount = "40.00";
    order.shipping_address.recipient_name = "Jane Doe";
    order.shipping_address.phone = "+1-555-0100";
    order.shipping_address.address_line_1 = "123 Main St";
    order.shipping_address.address_line_2 = "Apt 4";
    order.shipping_address.city = "Springfield";
    order.shipping_address.state = "IL";
    order.shipping_address.postal_code = "62701";
    order.shipping_address.country_code = "US";
    order.created_at = "2026-01-01 00:00:00";
    order.updated_at = "2026-01-02 00:00:00";

    OrderItem item;
    item.id = 11;
    item.order_id = 5;
    item.product_id = 9;
    item.product_name = "Wireless Mouse";
    item.product_slug = "wireless-mouse";
    item.product_sku = "WM-001";
    item.unit_price = "19.99";
    item.quantity = 2;
    item.line_total = "39.98";
    item.created_at = "2026-01-01 00:00:00";
    item.updated_at = "2026-01-01 00:00:00";
    order.items.push_back(item);

    Json::Value json = order_to_json(order);
    EXPECT_EQ(json["id"].asUInt64(), 5U);
    EXPECT_EQ(json["user_id"].asUInt64(), 7U);
    EXPECT_EQ(json["status"].asString(), "confirmed");
    EXPECT_EQ(json["subtotal"].asString(), "40.00");
    EXPECT_EQ(json["total_amount"].asString(), "40.00");
    EXPECT_TRUE(json["cancelled_at"].isNull());
    EXPECT_EQ(json["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["updated_at"].asString(), "2026-01-02 00:00:00");
    ASSERT_TRUE(json["shipping_address"].isObject());
    EXPECT_EQ(json["shipping_address"]["recipient_name"].asString(), "Jane Doe");
    EXPECT_EQ(json["shipping_address"]["phone"].asString(), "+1-555-0100");
    EXPECT_EQ(json["shipping_address"]["address_line_1"].asString(), "123 Main St");
    EXPECT_EQ(json["shipping_address"]["address_line_2"].asString(), "Apt 4");
    EXPECT_EQ(json["shipping_address"]["city"].asString(), "Springfield");
    EXPECT_EQ(json["shipping_address"]["state"].asString(), "IL");
    EXPECT_EQ(json["shipping_address"]["postal_code"].asString(), "62701");
    EXPECT_EQ(json["shipping_address"]["country_code"].asString(), "US");
    ASSERT_TRUE(json["items"].isArray());
    ASSERT_EQ(json["items"].size(), 1U);
    EXPECT_EQ(json["items"][0]["id"].asUInt64(), 11U);
    EXPECT_EQ(json["items"][0]["product_id"].asUInt64(), 9U);
    EXPECT_EQ(json["items"][0]["product_name"].asString(), "Wireless Mouse");
    EXPECT_EQ(json["items"][0]["product_slug"].asString(), "wireless-mouse");
    EXPECT_EQ(json["items"][0]["product_sku"].asString(), "WM-001");
    EXPECT_EQ(json["items"][0]["unit_price"].asString(), "19.99");
    EXPECT_EQ(json["items"][0]["quantity"].asUInt(), 2U);
    EXPECT_EQ(json["items"][0]["line_total"].asString(), "39.98");
    EXPECT_EQ(json["items"][0]["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["items"][0]["updated_at"].asString(), "2026-01-01 00:00:00");

    order.shipping_address.address_line_2 = std::nullopt;
    order.shipping_address.state = std::nullopt;
    order.status = OrderStatus::cancelled;
    order.cancelled_at = "2026-01-03 00:00:00";
    json = order_to_json(order);
    EXPECT_TRUE(json["shipping_address"]["address_line_2"].isNull());
    EXPECT_TRUE(json["shipping_address"]["state"].isNull());
    EXPECT_EQ(json["status"].asString(), "cancelled");
    EXPECT_EQ(json["cancelled_at"].asString(), "2026-01-03 00:00:00");
}

TEST(OrderPayloadTest, ParsesCheckoutAndStatusUpdatePayloads) {
    const CheckoutInput checkout = parse_checkout_input(parse_json(R"({"address_id": 4})"));
    EXPECT_EQ(checkout.address_id, 4U);

    const auto expect_checkout_field = [](const char* body) {
        try {
            [[maybe_unused]] const auto ignored = parse_checkout_input(parse_json(body));
            FAIL() << "expected validation failure for " << body;
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::validation_failed);
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, "address_id");
        }
    };
    expect_checkout_field(R"({})");
    expect_checkout_field(R"({"address_id": 0})");
    expect_checkout_field(R"({"address_id": -1})");
    expect_checkout_field(R"({"address_id": "4"})");
    expect_checkout_field(R"({"address_id": 1.5})");
    expect_checkout_field(R"({"address_id": null})");

    const UpdateOrderStatusInput confirmed = parse_update_order_status_input(parse_json(R"({"status": "confirmed"})"));
    EXPECT_EQ(confirmed.status, OrderStatus::confirmed);
    EXPECT_EQ(parse_update_order_status_input(parse_json(R"({"status": "pending"})")).status, OrderStatus::pending);
    EXPECT_EQ(parse_update_order_status_input(parse_json(R"({"status": "processing"})")).status,
              OrderStatus::processing);
    EXPECT_EQ(parse_update_order_status_input(parse_json(R"({"status": "shipped"})")).status, OrderStatus::shipped);
    EXPECT_EQ(parse_update_order_status_input(parse_json(R"({"status": "delivered"})")).status, OrderStatus::delivered);
    EXPECT_EQ(parse_update_order_status_input(parse_json(R"({"status": "cancelled"})")).status, OrderStatus::cancelled);

    const auto expect_status_error = [](const char* body) {
        try {
            [[maybe_unused]] const auto ignored = parse_update_order_status_input(parse_json(body));
            FAIL() << "expected validation failure for " << body;
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::validation_failed);
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, "status");
        }
    };
    expect_status_error(R"({})");
    expect_status_error(R"({"status": 2})");
    expect_status_error(R"({"status": "unknown"})");
    expect_status_error(R"({"status": null})");
}

TEST(OrderPayloadTest, ParsesAndValidatesOrderListQuery) {
    const OrderListQuery defaults = parse_order_list_query(drogon::HttpRequest::newHttpRequest(), true);
    EXPECT_EQ(defaults.page, 1U);
    EXPECT_EQ(defaults.per_page, 20U);
    EXPECT_FALSE(defaults.status.has_value());
    EXPECT_FALSE(defaults.user_id.has_value());
    EXPECT_EQ(defaults.sort_by, OrderSortField::created_at);
    EXPECT_EQ(defaults.sort_order, OrderSortOrder::descending);

    const auto request = request_with_parameters({
        {"page", "2"},
        {"per_page", "50"},
        {"status", "processing"},
        {"user_id", "7"},
        {"sort_by", "total_amount"},
        {"sort_order", "asc"},
    });
    const OrderListQuery query = parse_order_list_query(request, true);
    EXPECT_EQ(query.page, 2U);
    EXPECT_EQ(query.per_page, 50U);
    ASSERT_TRUE(query.status.has_value());
    EXPECT_EQ(*query.status, OrderStatus::processing);
    ASSERT_TRUE(query.user_id.has_value());
    EXPECT_EQ(*query.user_id, 7U);
    EXPECT_EQ(query.sort_by, OrderSortField::total_amount);
    EXPECT_EQ(query.sort_order, OrderSortOrder::ascending);

    const OrderListQuery customer_query = parse_order_list_query(request, false);
    EXPECT_FALSE(customer_query.user_id.has_value());

    const auto ignored_user = request_with_parameters({{"user_id", "0"}});
    const OrderListQuery ignored_query = parse_order_list_query(ignored_user, false);
    EXPECT_FALSE(ignored_query.user_id.has_value());

    const auto invalid = request_with_parameters({
        {"page", "0"},
        {"per_page", "101"},
        {"status", "bogus"},
        {"user_id", "0"},
        {"sort_by", "status"},
        {"sort_order", "up"},
    });
    try {
        [[maybe_unused]] const auto ignored = parse_order_list_query(invalid, true);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 6U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "status");
        EXPECT_EQ(error.details()[3].field, "user_id");
        EXPECT_EQ(error.details()[4].field, "sort_by");
        EXPECT_EQ(error.details()[5].field, "sort_order");
    }
}
