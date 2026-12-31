#include "nexcart/domain/orders/order.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::orders {

std::string_view to_string(OrderStatus status) noexcept {
    switch (status) {
    case OrderStatus::pending:
        return "pending";
    case OrderStatus::confirmed:
        return "confirmed";
    case OrderStatus::processing:
        return "processing";
    case OrderStatus::shipped:
        return "shipped";
    case OrderStatus::delivered:
        return "delivered";
    case OrderStatus::cancelled:
        return "cancelled";
    }
    return "";
}

std::optional<OrderStatus> parse_order_status(std::string_view value) noexcept {
    if (value == "pending") {
        return OrderStatus::pending;
    }
    if (value == "confirmed") {
        return OrderStatus::confirmed;
    }
    if (value == "processing") {
        return OrderStatus::processing;
    }
    if (value == "shipped") {
        return OrderStatus::shipped;
    }
    if (value == "delivered") {
        return OrderStatus::delivered;
    }
    if (value == "cancelled") {
        return OrderStatus::cancelled;
    }
    return std::nullopt;
}

bool can_transition(OrderStatus from, OrderStatus to) noexcept {
    switch (from) {
    case OrderStatus::pending:
        return to == OrderStatus::confirmed || to == OrderStatus::cancelled;
    case OrderStatus::confirmed:
        return to == OrderStatus::processing || to == OrderStatus::cancelled;
    case OrderStatus::processing:
        return to == OrderStatus::shipped || to == OrderStatus::cancelled;
    case OrderStatus::shipped:
        return to == OrderStatus::delivered;
    case OrderStatus::delivered:
        return false;
    case OrderStatus::cancelled:
        return false;
    }
    return false;
}

bool is_customer_cancellable(OrderStatus status) noexcept {
    return status == OrderStatus::pending;
}

}
