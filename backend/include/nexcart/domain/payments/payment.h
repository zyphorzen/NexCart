#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace nexcart::domain::payments {

inline constexpr std::size_t maximum_idempotency_key_length = 100U;
inline constexpr std::string_view default_payment_currency = "USD";

enum class PaymentStatus {
    pending,
    paid,
    failed,
    cancelled,
    refunded,
};

[[nodiscard]] std::string_view to_string(PaymentStatus status) noexcept;
[[nodiscard]] std::optional<PaymentStatus> parse_payment_status(std::string_view value) noexcept;
[[nodiscard]] bool can_transition(PaymentStatus from, PaymentStatus to) noexcept;

struct Payment {
    std::uint64_t id{0};
    std::uint64_t order_id{0};
    std::uint64_t user_id{0};
    std::string provider;
    std::string provider_reference;
    std::string idempotency_key;
    PaymentStatus status{PaymentStatus::pending};
    std::string amount;
    std::string currency;
    std::optional<std::string> failure_reason;
    std::optional<std::string> paid_at;
    std::string created_at;
    std::string updated_at;
};

}
