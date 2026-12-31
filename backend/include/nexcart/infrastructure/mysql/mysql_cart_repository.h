#pragma once

#include <cstdint>
#include <optional>

#include "nexcart/domain/cart/cart_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlCartRepository final : public domain::cart::CartRepository {
public:
    explicit MysqlCartRepository(database::DbClientProvider client_provider);

    [[nodiscard]] domain::cart::Cart get_or_create_by_user_id(std::uint64_t user_id) override;
    [[nodiscard]] std::optional<domain::cart::CartItem> find_item_for_user(std::uint64_t user_id,
                                                                           std::uint64_t item_id) override;
    [[nodiscard]] domain::cart::CartItemMutationResult add_item(std::uint64_t cart_id, std::uint64_t product_id,
                                                                std::uint32_t quantity,
                                                                std::uint32_t available_quantity) override;
    bool update_item_quantity(std::uint64_t user_id, std::uint64_t item_id, std::uint32_t quantity) override;
    bool remove_item(std::uint64_t user_id, std::uint64_t item_id) override;

private:
    database::DbClientProvider client_provider_;
};

}
