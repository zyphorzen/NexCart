#include "nexcart/http/admin_order_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/orders/order_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/order_payload.h"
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

AdminOrderController::AdminOrderController(std::shared_ptr<application::orders::OrderService> order_service)
    : order_service_(std::move(order_service)) {}

void AdminOrderController::list_orders(const drogon::HttpRequestPtr& request,
                                       std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_order_list_query(request, true);
    const auto result = order_service_->list_all_orders(identity.role, query);
    Json::Value data{Json::arrayValue};
    for (const auto& order : result.orders) {
        data.append(order_to_json(order));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void AdminOrderController::get_order(const drogon::HttpRequestPtr& request,
                                     std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto order_id = parse_path_id(request, "id");
    const auto order = order_service_->get_any_order(identity.role, order_id);
    callback(success_response(order_to_json(order)));
}

void AdminOrderController::update_order_status(const drogon::HttpRequestPtr& request,
                                               std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto order_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto order =
        order_service_->update_order_status(identity.role, order_id, parse_update_order_status_input(body));
    callback(success_response(order_to_json(order)));
}

}
