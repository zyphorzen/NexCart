#include "nexcart/http/authorization_middleware.h"

#include <memory>
#include <utility>

#include "nexcart/core/error.h"
#include "nexcart/domain/authorization/permission.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"

namespace nexcart::http {
namespace {

void enforce_permission(const drogon::HttpRequestPtr& request, const drogon::MiddlewareNextCallback& next_callback,
                        const drogon::MiddlewareCallback& callback,
                        const application::authorization::AuthorizationService& authorization_service,
                        domain::authorization::Permission permission) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        callback(error_response(core::ErrorCode::unauthorized));
        return;
    }

    try {
        authorization_service.require_permission(identity->role, permission);
    } catch (const core::AppError& error) {
        callback(error_response(error));
        return;
    }
    next_callback(drogon::MiddlewareCallback{callback});
}

}

AdminAuthorizationMiddleware::AdminAuthorizationMiddleware(
    std::shared_ptr<application::authorization::AuthorizationService> authorization_service)
    : authorization_service_(std::move(authorization_service)) {}

void AdminAuthorizationMiddleware::invoke(const drogon::HttpRequestPtr& request,
                                          drogon::MiddlewareNextCallback&& next_callback,
                                          drogon::MiddlewareCallback&& callback) {
    enforce_permission(request, next_callback, callback, *authorization_service_,
                       domain::authorization::Permission::access_admin_area);
}

CustomerAuthorizationMiddleware::CustomerAuthorizationMiddleware(
    std::shared_ptr<application::authorization::AuthorizationService> authorization_service)
    : authorization_service_(std::move(authorization_service)) {}

void CustomerAuthorizationMiddleware::invoke(const drogon::HttpRequestPtr& request,
                                             drogon::MiddlewareNextCallback&& next_callback,
                                             drogon::MiddlewareCallback&& callback) {
    enforce_permission(request, next_callback, callback, *authorization_service_,
                       domain::authorization::Permission::access_customer_area);
}

}
