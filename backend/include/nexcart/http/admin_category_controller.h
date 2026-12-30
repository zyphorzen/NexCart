#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/categories/category_service.h"

namespace nexcart::http {

class AdminCategoryController : public drogon::HttpController<AdminCategoryController, false> {
public:
    explicit AdminCategoryController(std::shared_ptr<application::categories::CategoryService> category_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminCategoryController::list_categories, "/api/v1/admin/categories", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminCategoryController::create_category, "/api/v1/admin/categories", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminCategoryController::get_category, "/api/v1/admin/categories/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminCategoryController::update_category, "/api/v1/admin/categories/{id}", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminCategoryController::delete_category, "/api/v1/admin/categories/{id}", drogon::Delete,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void list_categories(const drogon::HttpRequestPtr& request,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void create_category(const drogon::HttpRequestPtr& request,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_category(const drogon::HttpRequestPtr& request,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_category(const drogon::HttpRequestPtr& request,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void delete_category(const drogon::HttpRequestPtr& request,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::categories::CategoryService> category_service_;
};

}
