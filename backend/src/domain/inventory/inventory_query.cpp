#include "nexcart/domain/inventory/inventory_query.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::inventory {

std::optional<InventorySortField> parse_inventory_sort_field(std::string_view value) noexcept {
    if (value == "product_id") {
        return InventorySortField::product_id;
    }
    if (value == "quantity_on_hand") {
        return InventorySortField::quantity_on_hand;
    }
    if (value == "quantity_available") {
        return InventorySortField::quantity_available;
    }
    if (value == "updated_at") {
        return InventorySortField::updated_at;
    }
    return std::nullopt;
}

std::string_view to_string(InventorySortField field) noexcept {
    switch (field) {
    case InventorySortField::product_id:
        return "product_id";
    case InventorySortField::quantity_on_hand:
        return "quantity_on_hand";
    case InventorySortField::quantity_available:
        return "quantity_available";
    case InventorySortField::updated_at:
        return "updated_at";
    }
    return "";
}

std::optional<InventorySortOrder> parse_inventory_sort_order(std::string_view value) noexcept {
    if (value == "asc") {
        return InventorySortOrder::ascending;
    }
    if (value == "desc") {
        return InventorySortOrder::descending;
    }
    return std::nullopt;
}

std::string_view to_string(InventorySortOrder order) noexcept {
    switch (order) {
    case InventorySortOrder::ascending:
        return "asc";
    case InventorySortOrder::descending:
        return "desc";
    }
    return "";
}

}
