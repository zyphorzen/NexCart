#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"

namespace nexcart::domain::inventory {

class InventoryRepository {
public:
    virtual ~InventoryRepository() = default;

    [[nodiscard]] virtual std::optional<InventoryItem> find_by_product_id(std::uint64_t product_id) = 0;
    [[nodiscard]] virtual InventoryItem find_or_create_by_product_id(std::uint64_t product_id) = 0;
    [[nodiscard]] virtual InventoryListResult list(const InventoryListQuery& query) = 0;
    [[nodiscard]] virtual InventoryItem update_low_stock_threshold(std::uint64_t product_id,
                                                                   std::uint32_t threshold) = 0;
    [[nodiscard]] virtual InventoryAdjustment adjust(std::uint64_t product_id, std::int64_t delta,
                                                     const std::optional<std::string>& reason) = 0;
    [[nodiscard]] virtual InventoryAdjustmentListResult list_adjustments(std::uint64_t product_id,
                                                                         const InventoryAdjustmentListQuery& query) = 0;
    [[nodiscard]] virtual InventoryItem reserve(std::uint64_t product_id, std::uint32_t quantity) = 0;
    [[nodiscard]] virtual InventoryItem release(std::uint64_t product_id, std::uint32_t quantity) = 0;
    [[nodiscard]] virtual InventoryItem commit_reserved(std::uint64_t product_id, std::uint32_t quantity) = 0;
};

}
