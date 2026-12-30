#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/users/user_service.h"

namespace nexcart::http {

class UserController : public drogon::HttpController<UserController, false> {
public:
    explicit UserController(std::shared_ptr<application::users::UserService> user_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(UserController::get_profile, "/api/v1/users/me", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(UserController::update_profile, "/api/v1/users/me", drogon::Patch, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(UserController::list_addresses, "/api/v1/users/me/addresses", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(UserController::create_address, "/api/v1/users/me/addresses", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(UserController::get_address, "/api/v1/users/me/addresses/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(UserController::update_address, "/api/v1/users/me/addresses/{id}", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(UserController::delete_address, "/api/v1/users/me/addresses/{id}", drogon::Delete,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    METHOD_LIST_END

    void get_profile(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_profile(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void list_addresses(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void create_address(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_address(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_address(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void delete_address(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::users::UserService> user_service_;
};

}
