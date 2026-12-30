#include "nexcart/http/admin_inventory_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/inventory_payload.h"
#include "nexcart/http/payload_helpers.h"

namespace nexcart::http {
namespace {

AuthenticatedIdentity require_identity(const drogon::HttpRequestPtr& request) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    return *identity;
}

}

AdminInventoryController::AdminInventoryController(
    std::shared_ptr<application::inventory::InventoryService> inventory_service)
    : inventory_service_(std::move(inventory_service)) {}

void AdminInventoryController::list_inventory(const drogon::HttpRequestPtr& request,
                                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_inventory_list_query(request);
    const auto result = inventory_service_->list_inventory(identity.role, query);
    Json::Value data{Json::arrayValue};
    for (const auto& item : result.items) {
        data.append(inventory_item_to_json(item));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void AdminInventoryController::get_inventory(const drogon::HttpRequestPtr& request,
                                             std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    const auto item = inventory_service_->get_inventory(identity.role, product_id);
    callback(success_response(inventory_item_to_json(item)));
}

void AdminInventoryController::update_inventory(const drogon::HttpRequestPtr& request,
                                                std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto item =
        inventory_service_->update_inventory(identity.role, product_id, parse_update_inventory_input(body));
    callback(success_response(inventory_item_to_json(item)));
}

void AdminInventoryController::list_adjustments(const drogon::HttpRequestPtr& request,
                                                std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    const auto query = parse_inventory_adjustment_list_query(request);
    const auto result = inventory_service_->list_adjustments(identity.role, product_id, query);
    Json::Value data{Json::arrayValue};
    for (const auto& adjustment : result.adjustments) {
        data.append(inventory_adjustment_to_json(adjustment));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void AdminInventoryController::create_adjustment(const drogon::HttpRequestPtr& request,
                                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto adjustment =
        inventory_service_->adjust_stock(identity.role, product_id, parse_adjust_inventory_input(body));
    callback(success_response(inventory_adjustment_to_json(adjustment), drogon::k201Created));
}

}
