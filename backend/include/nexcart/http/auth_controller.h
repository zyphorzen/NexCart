#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/auth/auth_service.h"

namespace nexcart::http {

class AuthController : public drogon::HttpController<AuthController, false> {
public:
    explicit AuthController(std::shared_ptr<application::auth::AuthService> auth_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::register_account, "/api/v1/auth/register", drogon::Post);
    ADD_METHOD_TO(AuthController::login, "/api/v1/auth/login", drogon::Post);
    ADD_METHOD_TO(AuthController::refresh, "/api/v1/auth/refresh", drogon::Post);
    ADD_METHOD_TO(AuthController::logout, "/api/v1/auth/logout", drogon::Post, "nexcart::http::AuthMiddleware");
    ADD_METHOD_TO(AuthController::current_user, "/api/v1/auth/me", drogon::Get, "nexcart::http::AuthMiddleware");
    METHOD_LIST_END

    void register_account(const drogon::HttpRequestPtr& request,
                          std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void login(const drogon::HttpRequestPtr& request, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void refresh(const drogon::HttpRequestPtr& request, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void logout(const drogon::HttpRequestPtr& request, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void current_user(const drogon::HttpRequestPtr& request,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::auth::AuthService> auth_service_;
};

}
