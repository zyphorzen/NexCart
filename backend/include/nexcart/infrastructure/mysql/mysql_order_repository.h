#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/orders/order_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlOrderRepository final : public domain::orders::OrderRepository {
public:
    explicit MysqlOrderRepository(database::DbClientProvider client_provider);

    [[nodiscard]] domain::orders::Order create_from_cart(const domain::orders::OrderDraft& draft) override;
    [[nodiscard]] std::optional<domain::orders::Order> find_by_id(std::uint64_t order_id) override;
    [[nodiscard]] std::optional<domain::orders::Order> find_by_id_for_user(std::uint64_t order_id,
                                                                           std::uint64_t user_id) override;
    [[nodiscard]] domain::orders::OrderListResult list(const domain::orders::OrderListQuery& query) override;
    [[nodiscard]] domain::orders::Order update_status(std::uint64_t order_id,
                                                      domain::orders::OrderStatus expected_status,
                                                      domain::orders::OrderStatus new_status) override;
    [[nodiscard]] domain::orders::Order cancel(std::uint64_t order_id, std::optional<std::uint64_t> user_id,
                                               domain::orders::OrderStatus expected_status) override;

private:
    database::DbClientProvider client_provider_;
};

}
