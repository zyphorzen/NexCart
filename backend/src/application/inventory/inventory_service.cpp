#include "nexcart/application/inventory/inventory_service.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/validation.h"
#include "nexcart/domain/authorization/permission.h"

namespace nexcart::application::inventory {
namespace {

constexpr std::uint32_t maximum_quantity = 1000000000U;
constexpr std::int64_t maximum_delta = 1000000000;
constexpr std::size_t maximum_reason_length = 255;
constexpr std::size_t maximum_page = 1000000;
constexpr std::size_t maximum_per_page = 100;

void validate_pagination(std::size_t page, std::size_t per_page, std::vector<core::ErrorDetail>& details) {
    if (page < 1U || page > maximum_page) {
        details.push_back({"page", "must be between 1 and 1000000"});
    }
    if (per_page < 1U || per_page > maximum_per_page) {
        details.push_back({"per_page", "must be between 1 and 100"});
    }
}

}

InventoryService::InventoryService(domain::inventory::InventoryRepository& inventory,
                                   domain::products::ProductRepository& products,
                                   const authorization::AuthorizationService& authorization)
    : inventory_(inventory), products_(products), authorization_(authorization) {}

domain::inventory::InventoryListResult
InventoryService::list_inventory(std::string_view actor_role, const domain::inventory::InventoryListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_inventory);
    std::vector<core::ErrorDetail> details;
    validate_pagination(query.page, query.per_page, details);
    if (query.product_id.has_value() && *query.product_id == 0U) {
        details.push_back({"product_id", "must be a positive integer"});
    }
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return inventory_.list(query);
}

domain::inventory::InventoryItem InventoryService::get_inventory(std::string_view actor_role,
                                                                 std::uint64_t product_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_inventory);
    [[maybe_unused]] const auto product = require_product(product_id);
    return inventory_.find_or_create_by_product_id(product_id);
}

domain::inventory::InventoryItem InventoryService::update_inventory(std::string_view actor_role,
                                                                    std::uint64_t product_id,
                                                                    const UpdateInventoryInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_inventory);
    [[maybe_unused]] const auto product = require_product(product_id);
    if (!input.low_stock_threshold.has_value()) {
        throw core::AppError(core::ErrorCode::validation_failed, "At least one inventory field must be provided.");
    }

    std::vector<core::ErrorDetail> details;
    if (*input.low_stock_threshold > maximum_quantity) {
        details.push_back({"low_stock_threshold", "must be between 0 and 1000000000"});
    }
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return inventory_.update_low_stock_threshold(product_id, *input.low_stock_threshold);
}

domain::inventory::InventoryAdjustment InventoryService::adjust_stock(std::string_view actor_role,
                                                                      std::uint64_t product_id,
                                                                      const AdjustInventoryInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_inventory);
    [[maybe_unused]] const auto product = require_product(product_id);

    std::vector<core::ErrorDetail> details;
    if (input.delta == 0 || input.delta < -maximum_delta || input.delta > maximum_delta) {
        details.push_back({"delta", "must be a non-zero integer between -1000000000 and 1000000000"});
    }

    std::optional<std::string> reason;
    if (input.reason.has_value()) {
        std::string normalized = core::trim(*input.reason);
        if (!normalized.empty()) {
            if (normalized.size() > maximum_reason_length) {
                details.push_back({"reason", "must be at most 255 characters"});
            } else {
                reason = std::move(normalized);
            }
        }
    }

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return inventory_.adjust(product_id, input.delta, reason);
}

domain::inventory::InventoryAdjustmentListResult
InventoryService::list_adjustments(std::string_view actor_role, std::uint64_t product_id,
                                   const domain::inventory::InventoryAdjustmentListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_inventory);
    [[maybe_unused]] const auto product = require_product(product_id);
    std::vector<core::ErrorDetail> details;
    validate_pagination(query.page, query.per_page, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return inventory_.list_adjustments(product_id, query);
}

std::uint32_t InventoryService::available_quantity(std::uint64_t product_id) {
    [[maybe_unused]] const auto product = require_product(product_id);
    const auto item = inventory_.find_or_create_by_product_id(product_id);
    return domain::inventory::quantity_available(item);
}

domain::inventory::InventoryItem InventoryService::reserve_stock(std::uint64_t product_id, std::uint32_t quantity) {
    validate_stock_quantity(quantity);
    [[maybe_unused]] const auto product = require_product(product_id);
    return inventory_.reserve(product_id, quantity);
}

domain::inventory::InventoryItem InventoryService::release_stock(std::uint64_t product_id, std::uint32_t quantity) {
    validate_stock_quantity(quantity);
    [[maybe_unused]] const auto product = require_product(product_id);
    return inventory_.release(product_id, quantity);
}

domain::inventory::InventoryItem InventoryService::commit_reserved_stock(std::uint64_t product_id,
                                                                         std::uint32_t quantity) {
    validate_stock_quantity(quantity);
    [[maybe_unused]] const auto product = require_product(product_id);
    return inventory_.commit_reserved(product_id, quantity);
}

void InventoryService::provision_for_product(std::uint64_t product_id) {
    [[maybe_unused]] const auto item = inventory_.find_or_create_by_product_id(product_id);
}

domain::products::Product InventoryService::require_product(std::uint64_t product_id) {
    const auto product = products_.find_by_id(product_id);
    if (!product.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Product not found.");
    }
    return *product;
}

void InventoryService::validate_stock_quantity(std::uint32_t quantity) {
    if (quantity == 0U || quantity > maximum_quantity) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"quantity", "must be between 1 and 1000000000"}});
    }
}

}
