#include "nexcart/application/payments/payment_service.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/money.h"
#include "nexcart/core/validation.h"
#include "nexcart/domain/authorization/permission.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_provider.h"
#include "nexcart/domain/payments/payment_query.h"
#include "nexcart/domain/payments/payment_repository.h"

namespace nexcart::application::payments {
namespace {

constexpr std::size_t maximum_page = 1000000;
constexpr std::size_t maximum_per_page = 100;
constexpr std::size_t maximum_provider_length = 32;
constexpr std::size_t maximum_failure_reason_length = 255;

bool is_valid_idempotency_character(char character) noexcept {
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
           (character >= '0' && character <= '9') || character == '-' || character == '_' || character == '.' ||
           character == ':';
}

bool is_valid_idempotency_key(std::string_view value) noexcept {
    if (value.empty() || value.size() > domain::payments::maximum_idempotency_key_length) {
        return false;
    }
    for (const char character : value) {
        if (!is_valid_idempotency_character(character)) {
            return false;
        }
    }
    return true;
}

std::string default_failure_reason() {
    return "Payment verification failed.";
}

}

PaymentService::PaymentService(domain::payments::PaymentRepository& payments, domain::orders::OrderRepository& orders,
                               domain::payments::PaymentProvider& provider,
                               const authorization::AuthorizationService& authorization)
    : payments_(payments), orders_(orders), provider_(provider), authorization_(authorization) {}

PaymentCreationResult PaymentService::create_payment(std::string_view actor_role, std::uint64_t user_id,
                                                     const CreatePaymentInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::place_orders);

    std::vector<core::ErrorDetail> details;
    if (input.order_id == 0U) {
        details.push_back({"order_id", "must be a positive integer"});
    }
    const std::string idempotency_key = core::trim(input.idempotency_key);
    if (!is_valid_idempotency_key(idempotency_key)) {
        details.push_back(
            {"idempotency_key",
             "must be 1 to 100 characters using letters, numbers, hyphens, underscores, periods, or colons"});
    }
    std::string provider_name =
        input.provider.has_value() ? core::trim(*input.provider) : std::string{provider_.name()};
    if (provider_name != provider_.name()) {
        details.push_back({"provider", "must be mock"});
    }
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }

    const auto existing = payments_.find_by_idempotency_key(user_id, idempotency_key);
    if (existing.has_value()) {
        if (existing->order_id != input.order_id) {
            throw core::AppError(core::ErrorCode::conflict, "Idempotency key was already used for a different order.");
        }
        return PaymentCreationResult{*existing, false};
    }

    const auto order = orders_.find_by_id_for_user(input.order_id, user_id);
    if (!order.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Order not found.");
    }
    if (order->status != domain::orders::OrderStatus::pending) {
        throw core::AppError(core::ErrorCode::conflict, "Order is not payable.");
    }
    if (!core::parse_money_cents(order->total_amount).has_value()) {
        throw core::AppError(core::ErrorCode::internal_error);
    }

    const std::string currency{domain::payments::default_payment_currency};
    const auto initiation = provider_.initiate(domain::payments::PaymentInitiationRequest{
        .idempotency_key = idempotency_key,
        .amount = order->total_amount,
        .currency = currency,
    });
    if (initiation.provider_reference.empty()) {
        throw core::AppError(core::ErrorCode::service_unavailable, "Payment provider did not return a reference.");
    }

    domain::payments::PaymentDraft draft;
    draft.order_id = input.order_id;
    draft.user_id = user_id;
    draft.provider = provider_name;
    draft.provider_reference = initiation.provider_reference;
    draft.idempotency_key = idempotency_key;
    draft.amount = order->total_amount;
    draft.currency = currency;
    const auto result = payments_.create_idempotent(draft);
    return PaymentCreationResult{result.payment, result.created};
}

domain::payments::PaymentListResult PaymentService::list_payments(std::string_view actor_role, std::uint64_t user_id,
                                                                  const domain::payments::PaymentListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::view_own_orders);
    validate_query(query, false);
    domain::payments::PaymentListQuery scoped = query;
    scoped.user_id = user_id;
    return payments_.list(scoped);
}

domain::payments::Payment PaymentService::get_payment(std::string_view actor_role, std::uint64_t user_id,
                                                      std::uint64_t payment_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::view_own_orders);
    if (payment_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    const auto payment = payments_.find_by_id_for_user(payment_id, user_id);
    if (!payment.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Payment not found.");
    }
    return *payment;
}

domain::payments::Payment PaymentService::verify_payment(std::string_view actor_role, std::uint64_t user_id,
                                                         std::uint64_t payment_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::place_orders);
    if (payment_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    const auto payment = payments_.find_by_id_for_user(payment_id, user_id);
    if (!payment.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Payment not found.");
    }
    return verify_record(*payment);
}

domain::payments::Payment PaymentService::cancel_payment(std::string_view actor_role, std::uint64_t user_id,
                                                         std::uint64_t payment_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::place_orders);
    if (payment_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    const auto payment = payments_.find_by_id_for_user(payment_id, user_id);
    if (!payment.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Payment not found.");
    }
    if (!domain::payments::can_transition(payment->status, domain::payments::PaymentStatus::cancelled)) {
        throw core::AppError(core::ErrorCode::conflict, "Payment cannot be cancelled.");
    }
    return payments_.update_status(payment->id, payment->status, domain::payments::PaymentStatus::cancelled,
                                   std::nullopt);
}

domain::payments::PaymentListResult PaymentService::list_all_payments(std::string_view actor_role,
                                                                      const domain::payments::PaymentListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_payments);
    validate_query(query, true);
    return payments_.list(query);
}

domain::payments::Payment PaymentService::get_any_payment(std::string_view actor_role, std::uint64_t payment_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_payments);
    if (payment_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    return require_payment(payment_id);
}

domain::payments::Payment PaymentService::verify_any_payment(std::string_view actor_role, std::uint64_t payment_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_payments);
    if (payment_id == 0U) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"id", "must be a positive integer"}});
    }
    return verify_record(require_payment(payment_id));
}

domain::payments::Payment PaymentService::verify_record(const domain::payments::Payment& payment) {
    if (payment.status == domain::payments::PaymentStatus::paid) {
        return payment;
    }
    if (!domain::payments::can_transition(payment.status, domain::payments::PaymentStatus::paid)) {
        throw core::AppError(core::ErrorCode::conflict, "Payment cannot be verified.");
    }

    const auto verification = provider_.verify(domain::payments::PaymentVerificationRequest{
        .provider_reference = payment.provider_reference,
        .amount = payment.amount,
        .currency = payment.currency,
    });
    if (verification.outcome == domain::payments::PaymentVerificationOutcome::paid) {
        return payments_.update_status(payment.id, payment.status, domain::payments::PaymentStatus::paid, std::nullopt);
    }

    std::string failure_reason =
        verification.failure_reason.has_value() ? core::trim(*verification.failure_reason) : default_failure_reason();
    if (failure_reason.empty()) {
        failure_reason = default_failure_reason();
    } else if (failure_reason.size() > maximum_failure_reason_length) {
        failure_reason.resize(maximum_failure_reason_length);
    }
    return payments_.update_status(payment.id, payment.status, domain::payments::PaymentStatus::failed,
                                   std::move(failure_reason));
}

void PaymentService::validate_query(const domain::payments::PaymentListQuery& query, bool allow_user_filter) {
    std::vector<core::ErrorDetail> details;
    if (query.page < 1U || query.page > maximum_page) {
        details.push_back({"page", "must be between 1 and 1000000"});
    }
    if (query.per_page < 1U || query.per_page > maximum_per_page) {
        details.push_back({"per_page", "must be between 1 and 100"});
    }
    if (query.order_id.has_value() && *query.order_id == 0U) {
        details.push_back({"order_id", "must be a positive integer"});
    }
    if (allow_user_filter && query.user_id.has_value() && *query.user_id == 0U) {
        details.push_back({"user_id", "must be a positive integer"});
    }
    if (query.provider.has_value()) {
        const std::string trimmed = core::trim(*query.provider);
        if (trimmed.empty() || trimmed.size() > maximum_provider_length) {
            details.push_back({"provider", "must be between 1 and 32 characters"});
        }
    }
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
}

domain::payments::Payment PaymentService::require_payment(std::uint64_t payment_id) {
    const auto payment = payments_.find_by_id(payment_id);
    if (!payment.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Payment not found.");
    }
    return *payment;
}

}
