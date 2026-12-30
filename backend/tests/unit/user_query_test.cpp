#include <gtest/gtest.h>

#include <string_view>

#include "nexcart/domain/users/user_query.h"

namespace {

using nexcart::domain::users::parse_sort_order;
using nexcart::domain::users::parse_user_sort_field;
using nexcart::domain::users::SortOrder;
using nexcart::domain::users::to_string;
using nexcart::domain::users::UserSortField;

}

TEST(UserQueryTest, ParsesSupportedSortFieldsAndOrders) {
    EXPECT_EQ(parse_user_sort_field("created_at"), UserSortField::created_at);
    EXPECT_EQ(parse_user_sort_field("updated_at"), UserSortField::updated_at);
    EXPECT_EQ(parse_user_sort_field("email"), UserSortField::email);
    EXPECT_EQ(parse_user_sort_field("full_name"), UserSortField::full_name);
    EXPECT_FALSE(parse_user_sort_field("password_hash").has_value());
    EXPECT_FALSE(parse_user_sort_field("").has_value());

    EXPECT_EQ(to_string(UserSortField::created_at), "created_at");
    EXPECT_EQ(to_string(UserSortField::updated_at), "updated_at");
    EXPECT_EQ(to_string(UserSortField::email), "email");
    EXPECT_EQ(to_string(UserSortField::full_name), "full_name");

    EXPECT_EQ(parse_sort_order("asc"), SortOrder::ascending);
    EXPECT_EQ(parse_sort_order("desc"), SortOrder::descending);
    EXPECT_FALSE(parse_sort_order("ASC").has_value());
    EXPECT_FALSE(parse_sort_order("random").has_value());

    EXPECT_EQ(to_string(SortOrder::ascending), "asc");
    EXPECT_EQ(to_string(SortOrder::descending), "desc");
}
