#include "nexcart/http/admin_product_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/products/product_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/payload_helpers.h"
#include "nexcart/http/product_payload.h"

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

AdminProductController::AdminProductController(std::shared_ptr<application::products::ProductService> product_service)
    : product_service_(std::move(product_service)) {}

void AdminProductController::list_products(const drogon::HttpRequestPtr& request,
                                           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_product_list_query(request, true);
    const auto result = product_service_->list_products(identity.role, query);
    Json::Value data{Json::arrayValue};
    for (const auto& product : result.products) {
        data.append(product_to_json(product));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void AdminProductController::create_product(const drogon::HttpRequestPtr& request,
                                            std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const Json::Value body = require_json_object(request);
    const auto product = product_service_->create_product(identity.role, parse_create_product(body));
    callback(success_response(product_to_json(product), drogon::k201Created));
}

void AdminProductController::get_product(const drogon::HttpRequestPtr& request,
                                         std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    const auto product = product_service_->get_product(identity.role, product_id);
    callback(success_response(product_to_json(product)));
}

void AdminProductController::update_product(const drogon::HttpRequestPtr& request,
                                            std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto product = product_service_->update_product(identity.role, product_id, parse_update_product(body));
    callback(success_response(product_to_json(product)));
}

void AdminProductController::delete_product(const drogon::HttpRequestPtr& request,
                                            std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto product_id = parse_path_id(request, "id");
    product_service_->delete_product(identity.role, product_id);
    callback(no_content_response());
}

}
