#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nexcart::domain::cart {

inline constexpr std::uint32_t maximum_cart_item_quantity = 1000000U;

struct CartItem {
    std::uint64_t id{0};
    std::uint64_t cart_id{0};
    std::uint64_t product_id{0};
    std::uint32_t quantity{0};
    std::string created_at;
    std::string updated_at;
};

struct Cart {
    std::uint64_t id{0};
    std::uint64_t user_id{0};
    std::vector<CartItem> items;
    std::string created_at;
    std::string updated_at;
};

struct CartItemMutationResult {
    CartItem item;
    bool created{false};
};

}
