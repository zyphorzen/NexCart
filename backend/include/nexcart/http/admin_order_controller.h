#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/orders/order_service.h"

namespace nexcart::http {

class AdminOrderController : public drogon::HttpController<AdminOrderController, false> {
public:
    explicit AdminOrderController(std::shared_ptr<application::orders::OrderService> order_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminOrderController::list_orders, "/api/v1/admin/orders", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminOrderController::get_order, "/api/v1/admin/orders/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminOrderController::update_order_status, "/api/v1/admin/orders/{id}/status", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void list_orders(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_order(const drogon::HttpRequestPtr& request,
                   std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_order_status(const drogon::HttpRequestPtr& request,
                             std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::orders::OrderService> order_service_;
};

}
