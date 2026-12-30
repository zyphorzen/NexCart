#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/products/product_service.h"

namespace nexcart::http {

class AdminProductController : public drogon::HttpController<AdminProductController, false> {
public:
    explicit AdminProductController(std::shared_ptr<application::products::ProductService> product_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminProductController::list_products, "/api/v1/admin/products", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminProductController::create_product, "/api/v1/admin/products", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminProductController::get_product, "/api/v1/admin/products/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminProductController::update_product, "/api/v1/admin/products/{id}", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminProductController::delete_product, "/api/v1/admin/products/{id}", drogon::Delete,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void list_products(const drogon::HttpRequestPtr& request,
                       std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void create_product(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_product(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_product(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void delete_product(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::products::ProductService> product_service_;
};

}
