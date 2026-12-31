#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "nexcart/domain/orders/order.h"

namespace nexcart::domain::orders {

enum class OrderSortField {
    created_at,
    updated_at,
    total_amount,
};

enum class OrderSortOrder {
    ascending,
    descending,
};

struct OrderListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
    std::optional<OrderStatus> status;
    std::optional<std::uint64_t> user_id;
    OrderSortField sort_by{OrderSortField::created_at};
    OrderSortOrder sort_order{OrderSortOrder::descending};
};

struct OrderListResult {
    std::vector<Order> orders;
    std::uint64_t total_items{0};
};

[[nodiscard]] std::optional<OrderSortField> parse_order_sort_field(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(OrderSortField field) noexcept;
[[nodiscard]] std::optional<OrderSortOrder> parse_order_sort_order(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(OrderSortOrder order) noexcept;

}
