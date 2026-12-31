#include <gtest/gtest.h>

#include <string_view>

#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_query.h"

namespace {

using nexcart::domain::payments::can_transition;
using nexcart::domain::payments::parse_payment_sort_field;
using nexcart::domain::payments::parse_payment_sort_order;
using nexcart::domain::payments::parse_payment_status;
using nexcart::domain::payments::PaymentSortField;
using nexcart::domain::payments::PaymentSortOrder;
using nexcart::domain::payments::PaymentStatus;
using nexcart::domain::payments::to_string;

}

TEST(PaymentQueryTest, ParsesAndSerializesPaymentStatuses) {
    EXPECT_EQ(to_string(PaymentStatus::pending), "pending");
    EXPECT_EQ(to_string(PaymentStatus::paid), "paid");
    EXPECT_EQ(to_string(PaymentStatus::failed), "failed");
    EXPECT_EQ(to_string(PaymentStatus::cancelled), "cancelled");
    EXPECT_EQ(to_string(PaymentStatus::refunded), "refunded");

    for (const auto status : {PaymentStatus::pending, PaymentStatus::paid, PaymentStatus::failed,
                              PaymentStatus::cancelled, PaymentStatus::refunded}) {
        const auto parsed = parse_payment_status(to_string(status));
        ASSERT_TRUE(parsed.has_value());
        EXPECT_EQ(*parsed, status);
    }
    EXPECT_FALSE(parse_payment_status("unknown").has_value());
    EXPECT_FALSE(parse_payment_status("").has_value());

    EXPECT_TRUE(can_transition(PaymentStatus::pending, PaymentStatus::paid));
    EXPECT_TRUE(can_transition(PaymentStatus::pending, PaymentStatus::failed));
    EXPECT_TRUE(can_transition(PaymentStatus::pending, PaymentStatus::cancelled));
    EXPECT_TRUE(can_transition(PaymentStatus::paid, PaymentStatus::refunded));
    EXPECT_FALSE(can_transition(PaymentStatus::pending, PaymentStatus::refunded));
    EXPECT_FALSE(can_transition(PaymentStatus::paid, PaymentStatus::cancelled));
    EXPECT_FALSE(can_transition(PaymentStatus::failed, PaymentStatus::paid));
    EXPECT_FALSE(can_transition(PaymentStatus::cancelled, PaymentStatus::paid));
    EXPECT_FALSE(can_transition(PaymentStatus::refunded, PaymentStatus::paid));
    EXPECT_FALSE(can_transition(PaymentStatus::pending, PaymentStatus::pending));
}

TEST(PaymentQueryTest, ParsesAndSerializesPaymentSortOptions) {
    EXPECT_EQ(parse_payment_sort_field("created_at"), PaymentSortField::created_at);
    EXPECT_EQ(parse_payment_sort_field("updated_at"), PaymentSortField::updated_at);
    EXPECT_EQ(parse_payment_sort_field("amount"), PaymentSortField::amount);
    EXPECT_FALSE(parse_payment_sort_field("status").has_value());
    EXPECT_EQ(to_string(PaymentSortField::created_at), "created_at");
    EXPECT_EQ(to_string(PaymentSortField::updated_at), "updated_at");
    EXPECT_EQ(to_string(PaymentSortField::amount), "amount");

    EXPECT_EQ(parse_payment_sort_order("asc"), PaymentSortOrder::ascending);
    EXPECT_EQ(parse_payment_sort_order("desc"), PaymentSortOrder::descending);
    EXPECT_FALSE(parse_payment_sort_order("up").has_value());
    EXPECT_EQ(to_string(PaymentSortOrder::ascending), "asc");
    EXPECT_EQ(to_string(PaymentSortOrder::descending), "desc");
}
