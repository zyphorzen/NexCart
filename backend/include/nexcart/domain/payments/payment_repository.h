#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_query.h"

namespace nexcart::domain::payments {

struct PaymentDraft {
    std::uint64_t order_id{0};
    std::uint64_t user_id{0};
    std::string provider;
    std::string provider_reference;
    std::string idempotency_key;
    std::string amount;
    std::string currency;
};

struct PaymentCreationResult {
    Payment payment;
    bool created{false};
};

class PaymentRepository {
public:
    virtual ~PaymentRepository() = default;

    [[nodiscard]] virtual PaymentCreationResult create_idempotent(const PaymentDraft& draft) = 0;
    [[nodiscard]] virtual std::optional<Payment> find_by_id(std::uint64_t payment_id) = 0;
    [[nodiscard]] virtual std::optional<Payment> find_by_id_for_user(std::uint64_t payment_id,
                                                                     std::uint64_t user_id) = 0;
    [[nodiscard]] virtual std::optional<Payment> find_by_idempotency_key(std::uint64_t user_id,
                                                                         std::string_view idempotency_key) = 0;
    [[nodiscard]] virtual PaymentListResult list(const PaymentListQuery& query) = 0;
    [[nodiscard]] virtual Payment update_status(std::uint64_t payment_id, PaymentStatus expected_status,
                                                PaymentStatus new_status,
                                                std::optional<std::string> failure_reason) = 0;
};

}
