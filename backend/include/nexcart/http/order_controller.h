#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/orders/order_service.h"

namespace nexcart::http {

class OrderController : public drogon::HttpController<OrderController, false> {
public:
    explicit OrderController(std::shared_ptr<application::orders::OrderService> order_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(OrderController::create_order, "/api/v1/orders", drogon::Post, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(OrderController::list_orders, "/api/v1/orders", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(OrderController::get_order, "/api/v1/orders/{id}", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(OrderController::cancel_order, "/api/v1/orders/{id}/cancel", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    METHOD_LIST_END

    void create_order(const drogon::HttpRequestPtr& request,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void list_orders(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_order(const drogon::HttpRequestPtr& request,
                   std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void cancel_order(const drogon::HttpRequestPtr& request,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::orders::OrderService> order_service_;
};

}
