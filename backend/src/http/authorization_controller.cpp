#include "nexcart/http/authorization_controller.h"

#include <functional>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/authorization/permission.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"

namespace nexcart::http {
namespace {

Json::Value access_payload(std::string_view role, const std::vector<std::string_view>& permission_names) {
    Json::Value permissions{Json::arrayValue};
    for (const std::string_view permission : permission_names) {
        permissions.append(Json::Value{std::string{permission}});
    }

    Json::Value data{Json::objectValue};
    data["role"] = std::string{role};
    data["permissions"] = std::move(permissions);
    return data;
}

}

AuthorizationController::AuthorizationController(
    std::shared_ptr<application::authorization::AuthorizationService> authorization_service)
    : authorization_service_(std::move(authorization_service)) {}

void AuthorizationController::admin_access(const drogon::HttpRequestPtr& request,
                                           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    authorization_service_->require_permission(identity->role, domain::authorization::Permission::access_admin_area);
    callback(
        success_response(access_payload(identity->role, authorization_service_->permission_names(identity->role))));
}

void AuthorizationController::customer_access(const drogon::HttpRequestPtr& request,
                                              std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    authorization_service_->require_permission(identity->role, domain::authorization::Permission::access_customer_area);
    callback(
        success_response(access_payload(identity->role, authorization_service_->permission_names(identity->role))));
}

}
