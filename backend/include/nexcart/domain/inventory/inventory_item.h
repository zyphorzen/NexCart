#pragma once

#include <cstdint>
#include <string>

namespace nexcart::domain::inventory {

struct InventoryItem {
    std::uint64_t id{0};
    std::uint64_t product_id{0};
    std::uint32_t quantity_on_hand{0};
    std::uint32_t quantity_reserved{0};
    std::uint32_t low_stock_threshold{0};
    std::string created_at;
    std::string updated_at;
};

[[nodiscard]] inline std::uint32_t quantity_available(const InventoryItem& item) noexcept {
    return item.quantity_on_hand - item.quantity_reserved;
}

[[nodiscard]] inline bool is_low_stock(const InventoryItem& item) noexcept {
    return quantity_available(item) <= item.low_stock_threshold;
}

}
