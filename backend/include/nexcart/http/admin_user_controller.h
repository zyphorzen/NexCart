#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/users/user_service.h"

namespace nexcart::http {

class AdminUserController : public drogon::HttpController<AdminUserController, false> {
public:
    explicit AdminUserController(std::shared_ptr<application::users::UserService> user_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminUserController::list_users, "/api/v1/admin/users", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminUserController::get_user, "/api/v1/admin/users/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminUserController::update_user, "/api/v1/admin/users/{id}", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void list_users(const drogon::HttpRequestPtr& request,
                    std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_user(const drogon::HttpRequestPtr& request,
                  std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_user(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::users::UserService> user_service_;
};

}
