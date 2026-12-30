#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/products/product_service.h"

namespace nexcart::http {

class ProductController : public drogon::HttpController<ProductController, false> {
public:
    explicit ProductController(std::shared_ptr<application::products::ProductService> product_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProductController::list_products, "/api/v1/products", drogon::Get);
    ADD_METHOD_TO(ProductController::get_product, "/api/v1/products/{id}", drogon::Get);
    METHOD_LIST_END

    void list_products(const drogon::HttpRequestPtr& request,
                       std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_product(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::products::ProductService> product_service_;
};

}
