#include <gtest/gtest.h>

#include <string_view>

#include "nexcart/domain/inventory/inventory_query.h"

namespace {

using nexcart::domain::inventory::InventorySortField;
using nexcart::domain::inventory::InventorySortOrder;
using nexcart::domain::inventory::parse_inventory_sort_field;
using nexcart::domain::inventory::parse_inventory_sort_order;
using nexcart::domain::inventory::to_string;

}

TEST(InventoryQueryTest, ParsesSupportedSortFieldsAndOrders) {
    EXPECT_EQ(parse_inventory_sort_field("product_id"), InventorySortField::product_id);
    EXPECT_EQ(parse_inventory_sort_field("quantity_on_hand"), InventorySortField::quantity_on_hand);
    EXPECT_EQ(parse_inventory_sort_field("quantity_available"), InventorySortField::quantity_available);
    EXPECT_EQ(parse_inventory_sort_field("updated_at"), InventorySortField::updated_at);
    EXPECT_FALSE(parse_inventory_sort_field("quantity_reserved").has_value());
    EXPECT_FALSE(parse_inventory_sort_field("").has_value());

    EXPECT_EQ(to_string(InventorySortField::product_id), "product_id");
    EXPECT_EQ(to_string(InventorySortField::quantity_on_hand), "quantity_on_hand");
    EXPECT_EQ(to_string(InventorySortField::quantity_available), "quantity_available");
    EXPECT_EQ(to_string(InventorySortField::updated_at), "updated_at");

    EXPECT_EQ(parse_inventory_sort_order("asc"), InventorySortOrder::ascending);
    EXPECT_EQ(parse_inventory_sort_order("desc"), InventorySortOrder::descending);
    EXPECT_FALSE(parse_inventory_sort_order("ASC").has_value());
    EXPECT_FALSE(parse_inventory_sort_order("random").has_value());

    EXPECT_EQ(to_string(InventorySortOrder::ascending), "asc");
    EXPECT_EQ(to_string(InventorySortOrder::descending), "desc");
}
