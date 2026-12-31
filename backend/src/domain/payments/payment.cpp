#include "nexcart/domain/payments/payment.h"

#include <optional>
#include <string_view>

namespace nexcart::domain::payments {

std::string_view to_string(PaymentStatus status) noexcept {
    switch (status) {
    case PaymentStatus::pending:
        return "pending";
    case PaymentStatus::paid:
        return "paid";
    case PaymentStatus::failed:
        return "failed";
    case PaymentStatus::cancelled:
        return "cancelled";
    case PaymentStatus::refunded:
        return "refunded";
    }
    return "";
}

std::optional<PaymentStatus> parse_payment_status(std::string_view value) noexcept {
    if (value == "pending") {
        return PaymentStatus::pending;
    }
    if (value == "paid") {
        return PaymentStatus::paid;
    }
    if (value == "failed") {
        return PaymentStatus::failed;
    }
    if (value == "cancelled") {
        return PaymentStatus::cancelled;
    }
    if (value == "refunded") {
        return PaymentStatus::refunded;
    }
    return std::nullopt;
}

bool can_transition(PaymentStatus from, PaymentStatus to) noexcept {
    switch (from) {
    case PaymentStatus::pending:
        return to == PaymentStatus::paid || to == PaymentStatus::failed || to == PaymentStatus::cancelled;
    case PaymentStatus::paid:
        return to == PaymentStatus::refunded;
    case PaymentStatus::failed:
        return false;
    case PaymentStatus::cancelled:
        return false;
    case PaymentStatus::refunded:
        return false;
    }
    return false;
}

}
