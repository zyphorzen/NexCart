#include "nexcart/http/order_controller.h"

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

OrderController::OrderController(std::shared_ptr<application::orders::OrderService> order_service)
    : order_service_(std::move(order_service)) {}

void OrderController::create_order(const drogon::HttpRequestPtr& request,
                                   std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const Json::Value body = require_json_object(request);
    const auto order = order_service_->create_order(identity.role, identity.user_id, parse_checkout_input(body));
    callback(success_response(order_to_json(order), drogon::k201Created));
}

void OrderController::list_orders(const drogon::HttpRequestPtr& request,
                                  std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_order_list_query(request, false);
    const auto result = order_service_->list_orders(identity.role, identity.user_id, query);
    Json::Value data{Json::arrayValue};
    for (const auto& order : result.orders) {
        data.append(order_to_json(order));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void OrderController::get_order(const drogon::HttpRequestPtr& request,
                                std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto order_id = parse_path_id(request, "id");
    const auto order = order_service_->get_order(identity.role, identity.user_id, order_id);
    callback(success_response(order_to_json(order)));
}

void OrderController::cancel_order(const drogon::HttpRequestPtr& request,
                                   std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto order_id = parse_path_id(request, "id");
    const auto order = order_service_->cancel_order(identity.role, identity.user_id, order_id);
    callback(success_response(order_to_json(order)));
}

}
