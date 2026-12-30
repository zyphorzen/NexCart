#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/authorization/authorization_service.h"

namespace nexcart::http {

class AuthorizationController : public drogon::HttpController<AuthorizationController, false> {
public:
    explicit AuthorizationController(
        std::shared_ptr<application::authorization::AuthorizationService> authorization_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthorizationController::admin_access, "/api/v1/admin/access", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AuthorizationController::customer_access, "/api/v1/customer/access", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    METHOD_LIST_END

    void admin_access(const drogon::HttpRequestPtr& request,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void customer_access(const drogon::HttpRequestPtr& request,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::authorization::AuthorizationService> authorization_service_;
};

}
