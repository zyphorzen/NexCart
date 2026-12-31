#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/domain/payments/payment.h"

namespace nexcart::domain::payments {

enum class PaymentSortField {
    created_at,
    updated_at,
    amount,
};

enum class PaymentSortOrder {
    ascending,
    descending,
};

struct PaymentListQuery {
    std::size_t page{1};
    std::size_t per_page{20};
    std::optional<PaymentStatus> status;
    std::optional<std::uint64_t> order_id;
    std::optional<std::uint64_t> user_id;
    std::optional<std::string> provider;
    PaymentSortField sort_by{PaymentSortField::created_at};
    PaymentSortOrder sort_order{PaymentSortOrder::descending};
};

struct PaymentListResult {
    std::vector<Payment> payments;
    std::uint64_t total_items{0};
};

[[nodiscard]] std::optional<PaymentSortField> parse_payment_sort_field(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(PaymentSortField field) noexcept;
[[nodiscard]] std::optional<PaymentSortOrder> parse_payment_sort_order(std::string_view value) noexcept;
[[nodiscard]] std::string_view to_string(PaymentSortOrder order) noexcept;

}
