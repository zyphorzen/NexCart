#include <gtest/gtest.h>

#include <string_view>

#include "nexcart/domain/categories/category_query.h"

namespace {

using nexcart::domain::categories::CategorySortField;
using nexcart::domain::categories::CategorySortOrder;
using nexcart::domain::categories::parse_category_sort_field;
using nexcart::domain::categories::parse_category_sort_order;
using nexcart::domain::categories::to_string;

}

TEST(CategoryQueryTest, ParsesSupportedSortFieldsAndOrders) {
    EXPECT_EQ(parse_category_sort_field("name"), CategorySortField::name);
    EXPECT_EQ(parse_category_sort_field("created_at"), CategorySortField::created_at);
    EXPECT_EQ(parse_category_sort_field("updated_at"), CategorySortField::updated_at);
    EXPECT_FALSE(parse_category_sort_field("slug").has_value());
    EXPECT_FALSE(parse_category_sort_field("").has_value());

    EXPECT_EQ(to_string(CategorySortField::name), "name");
    EXPECT_EQ(to_string(CategorySortField::created_at), "created_at");
    EXPECT_EQ(to_string(CategorySortField::updated_at), "updated_at");

    EXPECT_EQ(parse_category_sort_order("asc"), CategorySortOrder::ascending);
    EXPECT_EQ(parse_category_sort_order("desc"), CategorySortOrder::descending);
    EXPECT_FALSE(parse_category_sort_order("ASC").has_value());
    EXPECT_FALSE(parse_category_sort_order("random").has_value());

    EXPECT_EQ(to_string(CategorySortOrder::ascending), "asc");
    EXPECT_EQ(to_string(CategorySortOrder::descending), "desc");
}
