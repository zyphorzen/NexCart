#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/cart/cart.h"

namespace nexcart::domain::cart {

class CartRepository {
public:
    virtual ~CartRepository() = default;

    [[nodiscard]] virtual Cart get_or_create_by_user_id(std::uint64_t user_id) = 0;
    [[nodiscard]] virtual std::optional<CartItem> find_item_for_user(std::uint64_t user_id, std::uint64_t item_id) = 0;
    [[nodiscard]] virtual CartItemMutationResult add_item(std::uint64_t cart_id, std::uint64_t product_id,
                                                          std::uint32_t quantity, std::uint32_t available_quantity) = 0;
    virtual bool update_item_quantity(std::uint64_t user_id, std::uint64_t item_id, std::uint32_t quantity) = 0;
    virtual bool remove_item(std::uint64_t user_id, std::uint64_t item_id) = 0;
};

}
