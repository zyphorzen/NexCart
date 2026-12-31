#include "nexcart/domain/payments/payment_query.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::payments {

std::optional<PaymentSortField> parse_payment_sort_field(std::string_view value) noexcept {
    if (value == "created_at") {
        return PaymentSortField::created_at;
    }
    if (value == "updated_at") {
        return PaymentSortField::updated_at;
    }
    if (value == "amount") {
        return PaymentSortField::amount;
    }
    return std::nullopt;
}

std::string_view to_string(PaymentSortField field) noexcept {
    switch (field) {
    case PaymentSortField::created_at:
        return "created_at";
    case PaymentSortField::updated_at:
        return "updated_at";
    case PaymentSortField::amount:
        return "amount";
    }
    return "";
}

std::optional<PaymentSortOrder> parse_payment_sort_order(std::string_view value) noexcept {
    if (value == "asc") {
        return PaymentSortOrder::ascending;
    }
    if (value == "desc") {
        return PaymentSortOrder::descending;
    }
    return std::nullopt;
}

std::string_view to_string(PaymentSortOrder order) noexcept {
    switch (order) {
    case PaymentSortOrder::ascending:
        return "asc";
    case PaymentSortOrder::descending:
        return "desc";
    }
    return "";
}

}
