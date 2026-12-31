#pragma once

#include <cstdint>
#include <string_view>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/domain/cart/cart_repository.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"
#include "nexcart/domain/orders/order_repository.h"
#include "nexcart/domain/products/product_repository.h"
#include "nexcart/domain/users/address.h"
#include "nexcart/domain/users/address_repository.h"

namespace nexcart::application::orders {

struct CheckoutInput {
    std::uint64_t address_id{0};
};

struct UpdateOrderStatusInput {
    domain::orders::OrderStatus status{domain::orders::OrderStatus::pending};
};

class OrderService {
public:
    OrderService(domain::orders::OrderRepository& orders, domain::cart::CartRepository& carts,
                 domain::users::AddressRepository& addresses, domain::products::ProductRepository& products,
                 inventory::InventoryService& inventory, const authorization::AuthorizationService& authorization);

    [[nodiscard]] domain::orders::Order create_order(std::string_view actor_role, std::uint64_t user_id,
                                                     const CheckoutInput& input);
    [[nodiscard]] domain::orders::OrderListResult list_orders(std::string_view actor_role, std::uint64_t user_id,
                                                              const domain::orders::OrderListQuery& query);
    [[nodiscard]] domain::orders::Order get_order(std::string_view actor_role, std::uint64_t user_id,
                                                  std::uint64_t order_id);
    [[nodiscard]] domain::orders::Order cancel_order(std::string_view actor_role, std::uint64_t user_id,
                                                     std::uint64_t order_id);

    [[nodiscard]] domain::orders::OrderListResult list_all_orders(std::string_view actor_role,
                                                                  const domain::orders::OrderListQuery& query);
    [[nodiscard]] domain::orders::Order get_any_order(std::string_view actor_role, std::uint64_t order_id);
    [[nodiscard]] domain::orders::Order update_order_status(std::string_view actor_role, std::uint64_t order_id,
                                                            const UpdateOrderStatusInput& input);

private:
    [[nodiscard]] domain::orders::OrderDraft
    build_order_draft(std::uint64_t user_id, const domain::users::Address& address, const domain::cart::Cart& cart);
    void validate_query(const domain::orders::OrderListQuery& query, bool allow_user_filter);
    [[nodiscard]] domain::orders::Order require_order(std::uint64_t order_id);

    domain::orders::OrderRepository& orders_;
    domain::cart::CartRepository& carts_;
    domain::users::AddressRepository& addresses_;
    domain::products::ProductRepository& products_;
    inventory::InventoryService& inventory_;
    const authorization::AuthorizationService& authorization_;
};

}
