#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/domain/orders/order_repository.h"
#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_provider.h"
#include "nexcart/domain/payments/payment_query.h"
#include "nexcart/domain/payments/payment_repository.h"

namespace nexcart::application::payments {

struct CreatePaymentInput {
    std::uint64_t order_id{0};
    std::optional<std::string> provider;
    std::string idempotency_key;
};

struct PaymentCreationResult {
    domain::payments::Payment payment;
    bool created{false};
};

class PaymentService {
public:
    PaymentService(domain::payments::PaymentRepository& payments, domain::orders::OrderRepository& orders,
                   domain::payments::PaymentProvider& provider,
                   const authorization::AuthorizationService& authorization);

    [[nodiscard]] PaymentCreationResult create_payment(std::string_view actor_role, std::uint64_t user_id,
                                                       const CreatePaymentInput& input);
    [[nodiscard]] domain::payments::PaymentListResult list_payments(std::string_view actor_role, std::uint64_t user_id,
                                                                    const domain::payments::PaymentListQuery& query);
    [[nodiscard]] domain::payments::Payment get_payment(std::string_view actor_role, std::uint64_t user_id,
                                                        std::uint64_t payment_id);
    [[nodiscard]] domain::payments::Payment verify_payment(std::string_view actor_role, std::uint64_t user_id,
                                                           std::uint64_t payment_id);
    [[nodiscard]] domain::payments::Payment cancel_payment(std::string_view actor_role, std::uint64_t user_id,
                                                           std::uint64_t payment_id);

    [[nodiscard]] domain::payments::PaymentListResult
    list_all_payments(std::string_view actor_role, const domain::payments::PaymentListQuery& query);
    [[nodiscard]] domain::payments::Payment get_any_payment(std::string_view actor_role, std::uint64_t payment_id);
    [[nodiscard]] domain::payments::Payment verify_any_payment(std::string_view actor_role, std::uint64_t payment_id);

private:
    [[nodiscard]] domain::payments::Payment verify_record(const domain::payments::Payment& payment);
    void validate_query(const domain::payments::PaymentListQuery& query, bool allow_user_filter);
    [[nodiscard]] domain::payments::Payment require_payment(std::uint64_t payment_id);

    domain::payments::PaymentRepository& payments_;
    domain::orders::OrderRepository& orders_;
    domain::payments::PaymentProvider& provider_;
    const authorization::AuthorizationService& authorization_;
};

}
