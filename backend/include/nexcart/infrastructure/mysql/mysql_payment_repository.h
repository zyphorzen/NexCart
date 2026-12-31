#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/domain/payments/payment_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlPaymentRepository final : public domain::payments::PaymentRepository {
public:
    explicit MysqlPaymentRepository(database::DbClientProvider client_provider);

    [[nodiscard]] domain::payments::PaymentCreationResult
    create_idempotent(const domain::payments::PaymentDraft& draft) override;
    [[nodiscard]] std::optional<domain::payments::Payment> find_by_id(std::uint64_t payment_id) override;
    [[nodiscard]] std::optional<domain::payments::Payment> find_by_id_for_user(std::uint64_t payment_id,
                                                                               std::uint64_t user_id) override;
    [[nodiscard]] std::optional<domain::payments::Payment>
    find_by_idempotency_key(std::uint64_t user_id, std::string_view idempotency_key) override;
    [[nodiscard]] domain::payments::PaymentListResult list(const domain::payments::PaymentListQuery& query) override;
    [[nodiscard]] domain::payments::Payment update_status(std::uint64_t payment_id,
                                                          domain::payments::PaymentStatus expected_status,
                                                          domain::payments::PaymentStatus new_status,
                                                          std::optional<std::string> failure_reason) override;

private:
    database::DbClientProvider client_provider_;
};

}
