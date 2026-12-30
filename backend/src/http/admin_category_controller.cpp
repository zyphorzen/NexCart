#include "nexcart/http/admin_category_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/categories/category_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/category_payload.h"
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

AdminCategoryController::AdminCategoryController(
    std::shared_ptr<application::categories::CategoryService> category_service)
    : category_service_(std::move(category_service)) {}

void AdminCategoryController::list_categories(const drogon::HttpRequestPtr& request,
                                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_category_list_query(request, true);
    const auto result = category_service_->list_categories(identity.role, query);
    Json::Value data{Json::arrayValue};
    for (const auto& category : result.categories) {
        data.append(category_to_json(category));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void AdminCategoryController::create_category(const drogon::HttpRequestPtr& request,
                                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const Json::Value body = require_json_object(request);
    const auto category = category_service_->create_category(identity.role, parse_create_category(body));
    callback(success_response(category_to_json(category), drogon::k201Created));
}

void AdminCategoryController::get_category(const drogon::HttpRequestPtr& request,
                                           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto category_id = parse_path_id(request, "id");
    const auto category = category_service_->get_category(identity.role, category_id);
    callback(success_response(category_to_json(category)));
}

void AdminCategoryController::update_category(const drogon::HttpRequestPtr& request,
                                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto category_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto category = category_service_->update_category(identity.role, category_id, parse_update_category(body));
    callback(success_response(category_to_json(category)));
}

void AdminCategoryController::delete_category(const drogon::HttpRequestPtr& request,
                                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto category_id = parse_path_id(request, "id");
    category_service_->delete_category(identity.role, category_id);
    callback(no_content_response());
}

}
