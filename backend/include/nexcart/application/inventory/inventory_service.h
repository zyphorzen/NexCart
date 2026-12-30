#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_provisioner.h"
#include "nexcart/domain/inventory/inventory_query.h"
#include "nexcart/domain/inventory/inventory_repository.h"
#include "nexcart/domain/products/product_repository.h"

namespace nexcart::application::inventory {

struct UpdateInventoryInput {
    std::optional<std::uint32_t> low_stock_threshold;
};

struct AdjustInventoryInput {
    std::int64_t delta{0};
    std::optional<std::string> reason;
};

class InventoryService final : public domain::inventory::InventoryProvisioner {
public:
    InventoryService(domain::inventory::InventoryRepository& inventory, domain::products::ProductRepository& products,
                     const authorization::AuthorizationService& authorization);

    [[nodiscard]] domain::inventory::InventoryListResult
    list_inventory(std::string_view actor_role, const domain::inventory::InventoryListQuery& query);
    [[nodiscard]] domain::inventory::InventoryItem get_inventory(std::string_view actor_role, std::uint64_t product_id);
    [[nodiscard]] domain::inventory::InventoryItem
    update_inventory(std::string_view actor_role, std::uint64_t product_id, const UpdateInventoryInput& input);
    [[nodiscard]] domain::inventory::InventoryAdjustment
    adjust_stock(std::string_view actor_role, std::uint64_t product_id, const AdjustInventoryInput& input);
    [[nodiscard]] domain::inventory::InventoryAdjustmentListResult
    list_adjustments(std::string_view actor_role, std::uint64_t product_id,
                     const domain::inventory::InventoryAdjustmentListQuery& query);

    [[nodiscard]] std::uint32_t available_quantity(std::uint64_t product_id);
    [[nodiscard]] domain::inventory::InventoryItem reserve_stock(std::uint64_t product_id, std::uint32_t quantity);
    [[nodiscard]] domain::inventory::InventoryItem release_stock(std::uint64_t product_id, std::uint32_t quantity);
    [[nodiscard]] domain::inventory::InventoryItem commit_reserved_stock(std::uint64_t product_id,
                                                                         std::uint32_t quantity);

    void provision_for_product(std::uint64_t product_id) override;

private:
    [[nodiscard]] domain::products::Product require_product(std::uint64_t product_id);
    static void validate_stock_quantity(std::uint32_t quantity);

    domain::inventory::InventoryRepository& inventory_;
    domain::products::ProductRepository& products_;
    const authorization::AuthorizationService& authorization_;
};

}
