#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"

namespace nexcart::domain::inventory {

enum class InventorySortField {
    product_id,
    quantity_on_hand,
    quantity_available,
    updated_at,
};

enum class InventorySortOrder {
    ascending,
    descending,
};

struct InventoryListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
    std::optional<std::uint64_t> product_id;
    std::optional<bool> low_stock;
    InventorySortField sort_by{InventorySortField::updated_at};
    InventorySortOrder sort_order{InventorySortOrder::descending};
};

struct InventoryListResult {
    std::vector<InventoryItem> items;
    std::uint64_t total_items{0};
};

struct InventoryAdjustmentListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
};

struct InventoryAdjustmentListResult {
    std::vector<InventoryAdjustment> adjustments;
    std::uint64_t total_items{0};
};

[[nodiscard]] std::optional<InventorySortField> parse_inventory_sort_field(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(InventorySortField field) noexcept;
[[nodiscard]] std::optional<InventorySortOrder> parse_inventory_sort_order(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(InventorySortOrder order) noexcept;

}
