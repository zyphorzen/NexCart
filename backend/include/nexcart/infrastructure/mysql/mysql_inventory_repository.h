#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "nexcart/domain/inventory/inventory_repository.h"
#include "nexcart/infrastructure/database/db_client_provider.h"

namespace nexcart::infrastructure::mysql {

class MysqlInventoryRepository final : public domain::inventory::InventoryRepository {
public:
    explicit MysqlInventoryRepository(database::DbClientProvider client_provider);

    [[nodiscard]] std::optional<domain::inventory::InventoryItem> find_by_product_id(std::uint64_t product_id) override;
    [[nodiscard]] domain::inventory::InventoryItem find_or_create_by_product_id(std::uint64_t product_id) override;
    [[nodiscard]] domain::inventory::InventoryListResult
    list(const domain::inventory::InventoryListQuery& query) override;
    [[nodiscard]] domain::inventory::InventoryItem update_low_stock_threshold(std::uint64_t product_id,
                                                                              std::uint32_t threshold) override;
    [[nodiscard]] domain::inventory::InventoryAdjustment adjust(std::uint64_t product_id, std::int64_t delta,
                                                                const std::optional<std::string>& reason) override;
    [[nodiscard]] domain::inventory::InventoryAdjustmentListResult
    list_adjustments(std::uint64_t product_id, const domain::inventory::InventoryAdjustmentListQuery& query) override;
    [[nodiscard]] domain::inventory::InventoryItem reserve(std::uint64_t product_id, std::uint32_t quantity) override;
    [[nodiscard]] domain::inventory::InventoryItem release(std::uint64_t product_id, std::uint32_t quantity) override;
    [[nodiscard]] domain::inventory::InventoryItem commit_reserved(std::uint64_t product_id,
                                                                   std::uint32_t quantity) override;

private:
    database::DbClientProvider client_provider_;
};

}
