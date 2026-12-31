#include "nexcart/http/cart_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/cart/cart_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/cart_payload.h"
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

CartController::CartController(std::shared_ptr<application::cart::CartService> cart_service)
    : cart_service_(std::move(cart_service)) {}

void CartController::get_cart(const drogon::HttpRequestPtr& request,
                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto cart = cart_service_->get_cart(identity.role, identity.user_id);
    callback(success_response(cart_to_json(cart)));
}

void CartController::add_item(const drogon::HttpRequestPtr& request,
                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const Json::Value body = require_json_object(request);
    const auto result = cart_service_->add_item(identity.role, identity.user_id, parse_add_cart_item(body));
    const drogon::HttpStatusCode status = result.item_created ? drogon::k201Created : drogon::k200OK;
    callback(success_response(cart_to_json(result.cart), status));
}

void CartController::update_item(const drogon::HttpRequestPtr& request,
                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto item_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto cart =
        cart_service_->update_item(identity.role, identity.user_id, item_id, parse_update_cart_item(body));
    callback(success_response(cart_to_json(cart)));
}

void CartController::remove_item(const drogon::HttpRequestPtr& request,
                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto item_id = parse_path_id(request, "id");
    cart_service_->remove_item(identity.role, identity.user_id, item_id);
    callback(no_content_response());
}

}
