#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/payments/payment_service.h"

namespace nexcart::http {

class PaymentController : public drogon::HttpController<PaymentController, false> {
public:
    explicit PaymentController(std::shared_ptr<application::payments::PaymentService> payment_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(PaymentController::create_payment, "/api/v1/payments", drogon::Post, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(PaymentController::list_payments, "/api/v1/payments", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(PaymentController::get_payment, "/api/v1/payments/{id}", drogon::Get, "nexcart::http::AuthMiddleware",
                  "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(PaymentController::verify_payment, "/api/v1/payments/{id}/verify", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    ADD_METHOD_TO(PaymentController::cancel_payment, "/api/v1/payments/{id}/cancel", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::CustomerAuthorizationMiddleware");
    METHOD_LIST_END

    void create_payment(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void list_payments(const drogon::HttpRequestPtr& request,
                       std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_payment(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void verify_payment(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void cancel_payment(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::payments::PaymentService> payment_service_;
};

}
