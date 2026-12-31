#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"

namespace nexcart::domain::orders {

struct OrderItemDraft {
    std::uint64_t product_id{0};
    std::string product_name;
    std::string product_slug;
    std::string product_sku;
    std::string unit_price;
    std::uint32_t quantity{0};
    std::string line_total;
};

struct OrderDraft {
    std::uint64_t user_id{0};
    std::uint64_t cart_id{0};
    std::string subtotal;
    std::string total_amount;
    ShippingAddress shipping_address;
    std::vector<OrderItemDraft> items;
};

class OrderRepository {
public:
    virtual ~OrderRepository() = default;

    [[nodiscard]] virtual Order create_from_cart(const OrderDraft& draft) = 0;
    [[nodiscard]] virtual std::optional<Order> find_by_id(std::uint64_t order_id) = 0;
    [[nodiscard]] virtual std::optional<Order> find_by_id_for_user(std::uint64_t order_id, std::uint64_t user_id) = 0;
    [[nodiscard]] virtual OrderListResult list(const OrderListQuery& query) = 0;
    [[nodiscard]] virtual Order update_status(std::uint64_t order_id, OrderStatus expected_status,
                                              OrderStatus new_status) = 0;
    [[nodiscard]] virtual Order cancel(std::uint64_t order_id, std::optional<std::uint64_t> user_id,
                                       OrderStatus expected_status) = 0;
};

}
