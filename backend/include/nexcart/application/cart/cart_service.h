#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/domain/cart/cart_repository.h"
#include "nexcart/domain/products/product_repository.h"

namespace nexcart::application::cart {

struct CartItemView {
    std::uint64_t id{0};
    std::uint64_t product_id{0};
    std::string name;
    std::string slug;
    std::string sku;
    std::string price;
    std::uint32_t quantity{0};
    std::string line_total;
    std::uint32_t available_quantity{0};
    bool is_available{false};
    std::string created_at;
    std::string updated_at;
};

struct CartView {
    std::uint64_t id{0};
    std::uint64_t user_id{0};
    std::vector<CartItemView> items;
    std::uint64_t total_quantity{0};
    std::string subtotal;
    std::string created_at;
    std::string updated_at;
};

struct AddCartItemInput {
    std::uint64_t product_id{0};
    std::uint32_t quantity{1};
};

struct UpdateCartItemInput {
    std::uint32_t quantity{0};
};

struct CartMutationResult {
    CartView cart;
    bool item_created{false};
};

class CartService {
public:
    CartService(domain::cart::CartRepository& carts, domain::products::ProductRepository& products,
                inventory::InventoryService& inventory, const authorization::AuthorizationService& authorization);

    [[nodiscard]] CartView get_cart(std::string_view actor_role, std::uint64_t user_id);
    [[nodiscard]] CartMutationResult add_item(std::string_view actor_role, std::uint64_t user_id,
                                              const AddCartItemInput& input);
    [[nodiscard]] CartView update_item(std::string_view actor_role, std::uint64_t user_id, std::uint64_t item_id,
                                       const UpdateCartItemInput& input);
    void remove_item(std::string_view actor_role, std::uint64_t user_id, std::uint64_t item_id);

private:
    [[nodiscard]] CartView load_cart_view(std::uint64_t user_id);
    [[nodiscard]] domain::products::Product require_active_product(std::uint64_t product_id);

    domain::cart::CartRepository& carts_;
    domain::products::ProductRepository& products_;
    inventory::InventoryService& inventory_;
    const authorization::AuthorizationService& authorization_;
};

}
