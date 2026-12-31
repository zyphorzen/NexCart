#include "nexcart/domain/orders/order_query.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::orders {

std::optional<OrderSortField> parse_order_sort_field(std::string_view value) noexcept {
    if (value == "created_at") {
        return OrderSortField::created_at;
    }
    if (value == "updated_at") {
        return OrderSortField::updated_at;
    }
    if (value == "total_amount") {
        return OrderSortField::total_amount;
    }
    return std::nullopt;
}

std::string_view to_string(OrderSortField field) noexcept {
    switch (field) {
    case OrderSortField::created_at:
        return "created_at";
    case OrderSortField::updated_at:
        return "updated_at";
    case OrderSortField::total_amount:
        return "total_amount";
    }
    return "";
}

std::optional<OrderSortOrder> parse_order_sort_order(std::string_view value) noexcept {
    if (value == "asc") {
        return OrderSortOrder::ascending;
    }
    if (value == "desc") {
        return OrderSortOrder::descending;
    }
    return std::nullopt;
}

std::string_view to_string(OrderSortOrder order) noexcept {
    switch (order) {
    case OrderSortOrder::ascending:
        return "asc";
    case OrderSortOrder::descending:
        return "desc";
    }
    return "";
}

}
