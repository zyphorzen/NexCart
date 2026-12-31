#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/cart/cart_service.h"

namespace nexcart::http {

class CartController : public drogon::HttpController<CartController, false> {
public:
    explicit CartController(std::shared_ptr<application::cart::CartService> cart_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(CartController::get_cart, "/api/v1/cart", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(CartController::add_item, "/api/v1/cart/items", drogon::Post, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(CartController::update_item, "/api/v1/cart/items/{id}", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(CartController::remove_item, "/api/v1/cart/items/{id}", drogon::Delete,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    METHOD_LIST_END

    void get_cart(const drogon::HttpRequestPtr& request,
                  std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void add_item(const drogon::HttpRequestPtr& request,
                  std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_item(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void remove_item(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::cart::CartService> cart_service_;
};

}
