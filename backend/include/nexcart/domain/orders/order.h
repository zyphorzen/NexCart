#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace nexcart::domain::orders {

inline constexpr std::uint32_t maximum_order_item_quantity = 1000000U;

enum class OrderStatus {
    pending,
    confirmed,
    processing,
    shipped,
    delivered,
    cancelled,
};

[[nodiscard]] std::string_view to_string(OrderStatus status) noexcept;
[[nodiscard]] std::optional<OrderStatus> parse_order_status(std::string_view value) noexcept;
[[nodiscard]] bool can_transition(OrderStatus from, OrderStatus to) noexcept;
[[nodiscard]] bool is_customer_cancellable(OrderStatus status) noexcept;

struct ShippingAddress {
    std::string recipient_name;
    std::string phone;
    std::string address_line_1;
    std::optional<std::string> address_line_2;
    std::string city;
    std::optional<std::string> state;
    std::string postal_code;
    std::string country_code;
};

struct OrderItem {
    std::uint64_t id{0};
    std::uint64_t order_id{0};
    std::uint64_t product_id{0};
    std::string product_name;
    std::string product_slug;
    std::string product_sku;
    std::string unit_price;
    std::uint32_t quantity{0};
    std::string line_total;
    std::string created_at;
    std::string updated_at;
};

struct Order {
    std::uint64_t id{0};
    std::uint64_t user_id{0};
    OrderStatus status{OrderStatus::pending};
    std::string subtotal;
    std::string total_amount;
    ShippingAddress shipping_address;
    std::vector<OrderItem> items;
    std::optional<std::string> cancelled_at;
    std::string created_at;
    std::string updated_at;
};

}
