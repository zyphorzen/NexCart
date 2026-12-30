#pragma once

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"

namespace nexcart::http {

[[nodiscard]] Json::Value inventory_item_to_json(const domain::inventory::InventoryItem& item);
[[nodiscard]] Json::Value inventory_adjustment_to_json(const domain::inventory::InventoryAdjustment& adjustment);
[[nodiscard]] application::inventory::UpdateInventoryInput parse_update_inventory_input(const Json::Value& body);
[[nodiscard]] application::inventory::AdjustInventoryInput parse_adjust_inventory_input(const Json::Value& body);
[[nodiscard]] domain::inventory::InventoryListQuery parse_inventory_list_query(const drogon::HttpRequestPtr& request);
[[nodiscard]] domain::inventory::InventoryAdjustmentListQuery
parse_inventory_adjustment_list_query(const drogon::HttpRequestPtr& request);

}
