#include "nexcart/infrastructure/payments/mock_payment_provider.h"

#include <string>
#include <string_view>

#include "nexcart/domain/payments/payment_provider.h"

namespace nexcart::infrastructure::payments {
namespace {

constexpr std::string_view mock_reference_prefix = "mock_";
constexpr std::string_view failing_reference_prefix = "mock_fail_";

}

std::string_view MockPaymentProvider::name() const noexcept {
    return "mock";
}

domain::payments::PaymentInitiationResult
MockPaymentProvider::initiate(const domain::payments::PaymentInitiationRequest& request) {
    return domain::payments::PaymentInitiationResult{
        .provider_reference = std::string{mock_reference_prefix} + request.idempotency_key,
    };
}

domain::payments::PaymentVerificationResult
MockPaymentProvider::verify(const domain::payments::PaymentVerificationRequest& request) {
    if (request.provider_reference.rfind(mock_reference_prefix, 0U) != 0U) {
        return domain::payments::PaymentVerificationResult{
            .outcome = domain::payments::PaymentVerificationOutcome::failed,
            .failure_reason = std::string{"Unknown payment reference."},
        };
    }
    if (request.provider_reference.rfind(failing_reference_prefix, 0U) == 0U) {
        return domain::payments::PaymentVerificationResult{
            .outcome = domain::payments::PaymentVerificationOutcome::failed,
            .failure_reason = std::string{"Mock payment declined."},
        };
    }
    if (request.amount.empty() || request.currency.empty()) {
        return domain::payments::PaymentVerificationResult{
            .outcome = domain::payments::PaymentVerificationOutcome::failed,
            .failure_reason = std::string{"Payment details are incomplete."},
        };
    }
    return domain::payments::PaymentVerificationResult{
        .outcome = domain::payments::PaymentVerificationOutcome::paid,
        .failure_reason = std::nullopt,
    };
}

}
