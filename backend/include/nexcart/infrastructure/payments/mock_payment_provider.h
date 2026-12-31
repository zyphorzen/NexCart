#pragma once

#include <string_view>

#include "nexcart/domain/payments/payment_provider.h"

namespace nexcart::infrastructure::payments {

class MockPaymentProvider final : public domain::payments::PaymentProvider {
public:
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] domain::payments::PaymentInitiationResult
    initiate(const domain::payments::PaymentInitiationRequest& request) override;
    [[nodiscard]] domain::payments::PaymentVerificationResult
    verify(const domain::payments::PaymentVerificationRequest& request) override;
};

}
