#include <gtest/gtest.h>

#include <string_view>

#include "nexcart/domain/products/product_query.h"

namespace {

using nexcart::domain::products::parse_product_sort_field;
using nexcart::domain::products::parse_product_sort_order;
using nexcart::domain::products::ProductSortField;
using nexcart::domain::products::ProductSortOrder;
using nexcart::domain::products::to_string;

}

TEST(ProductQueryTest, ParsesSupportedSortFieldsAndOrders) {
    EXPECT_EQ(parse_product_sort_field("name"), ProductSortField::name);
    EXPECT_EQ(parse_product_sort_field("price"), ProductSortField::price);
    EXPECT_EQ(parse_product_sort_field("created_at"), ProductSortField::created_at);
    EXPECT_EQ(parse_product_sort_field("updated_at"), ProductSortField::updated_at);
    EXPECT_FALSE(parse_product_sort_field("sku").has_value());
    EXPECT_FALSE(parse_product_sort_field("").has_value());

    EXPECT_EQ(to_string(ProductSortField::name), "name");
    EXPECT_EQ(to_string(ProductSortField::price), "price");
    EXPECT_EQ(to_string(ProductSortField::created_at), "created_at");
    EXPECT_EQ(to_string(ProductSortField::updated_at), "updated_at");

    EXPECT_EQ(parse_product_sort_order("asc"), ProductSortOrder::ascending);
    EXPECT_EQ(parse_product_sort_order("desc"), ProductSortOrder::descending);
    EXPECT_FALSE(parse_product_sort_order("ASC").has_value());
    EXPECT_FALSE(parse_product_sort_order("random").has_value());

    EXPECT_EQ(to_string(ProductSortOrder::ascending), "asc");
    EXPECT_EQ(to_string(ProductSortOrder::descending), "desc");
}
