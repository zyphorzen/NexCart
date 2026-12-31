#include <gtest/gtest.h>

#include <optional>
#include <string_view>

#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"

namespace {

using nexcart::domain::orders::can_transition;
using nexcart::domain::orders::is_customer_cancellable;
using nexcart::domain::orders::OrderSortField;
using nexcart::domain::orders::OrderSortOrder;
using nexcart::domain::orders::OrderStatus;
using nexcart::domain::orders::parse_order_sort_field;
using nexcart::domain::orders::parse_order_sort_order;
using nexcart::domain::orders::parse_order_status;
using nexcart::domain::orders::to_string;

}

TEST(OrderQueryTest, ParsesAndSerializesOrderStatuses) {
    EXPECT_EQ(to_string(OrderStatus::pending), "pending");
    EXPECT_EQ(to_string(OrderStatus::confirmed), "confirmed");
    EXPECT_EQ(to_string(OrderStatus::processing), "processing");
    EXPECT_EQ(to_string(OrderStatus::shipped), "shipped");
    EXPECT_EQ(to_string(OrderStatus::delivered), "delivered");
    EXPECT_EQ(to_string(OrderStatus::cancelled), "cancelled");

    for (const auto status : {OrderStatus::pending, OrderStatus::confirmed, OrderStatus::processing,
                              OrderStatus::shipped, OrderStatus::delivered, OrderStatus::cancelled}) {
        const auto parsed = parse_order_status(to_string(status));
        ASSERT_TRUE(parsed.has_value());
        EXPECT_EQ(*parsed, status);
    }
    EXPECT_FALSE(parse_order_status("unknown").has_value());
    EXPECT_FALSE(parse_order_status("").has_value());

    EXPECT_TRUE(can_transition(OrderStatus::pending, OrderStatus::confirmed));
    EXPECT_TRUE(can_transition(OrderStatus::pending, OrderStatus::cancelled));
    EXPECT_TRUE(can_transition(OrderStatus::confirmed, OrderStatus::processing));
    EXPECT_TRUE(can_transition(OrderStatus::processing, OrderStatus::shipped));
    EXPECT_TRUE(can_transition(OrderStatus::shipped, OrderStatus::delivered));
    EXPECT_FALSE(can_transition(OrderStatus::pending, OrderStatus::shipped));
    EXPECT_FALSE(can_transition(OrderStatus::delivered, OrderStatus::cancelled));
    EXPECT_FALSE(can_transition(OrderStatus::cancelled, OrderStatus::confirmed));
    EXPECT_FALSE(can_transition(OrderStatus::pending, OrderStatus::pending));

    EXPECT_TRUE(is_customer_cancellable(OrderStatus::pending));
    EXPECT_FALSE(is_customer_cancellable(OrderStatus::confirmed));
    EXPECT_FALSE(is_customer_cancellable(OrderStatus::cancelled));
}

TEST(OrderQueryTest, ParsesAndSerializesOrderSortOptions) {
    EXPECT_EQ(parse_order_sort_field("created_at"), OrderSortField::created_at);
    EXPECT_EQ(parse_order_sort_field("updated_at"), OrderSortField::updated_at);
    EXPECT_EQ(parse_order_sort_field("total_amount"), OrderSortField::total_amount);
    EXPECT_FALSE(parse_order_sort_field("status").has_value());
    EXPECT_EQ(to_string(OrderSortField::created_at), "created_at");
    EXPECT_EQ(to_string(OrderSortField::updated_at), "updated_at");
    EXPECT_EQ(to_string(OrderSortField::total_amount), "total_amount");

    EXPECT_EQ(parse_order_sort_order("asc"), OrderSortOrder::ascending);
    EXPECT_EQ(parse_order_sort_order("desc"), OrderSortOrder::descending);
    EXPECT_FALSE(parse_order_sort_order("up").has_value());
    EXPECT_EQ(to_string(OrderSortOrder::ascending), "asc");
    EXPECT_EQ(to_string(OrderSortOrder::descending), "desc");
}
