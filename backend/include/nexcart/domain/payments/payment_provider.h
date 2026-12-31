#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace nexcart::domain::payments {

struct PaymentInitiationRequest {
    std::string idempotency_key;
    std::string amount;
    std::string currency;
};

struct PaymentInitiationResult {
    std::string provider_reference;
};

enum class PaymentVerificationOutcome {
    paid,
    failed,
};

struct PaymentVerificationRequest {
    std::string provider_reference;
    std::string amount;
    std::string currency;
};

struct PaymentVerificationResult {
    PaymentVerificationOutcome outcome{PaymentVerificationOutcome::failed};
    std::optional<std::string> failure_reason;
};

class PaymentProvider {
public:
    virtual ~PaymentProvider() = default;

    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
    [[nodiscard]] virtual PaymentInitiationResult initiate(const PaymentInitiationRequest& request) = 0;
    [[nodiscard]] virtual PaymentVerificationResult verify(const PaymentVerificationRequest& request) = 0;
};

}
