#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/payments/payment_service.h"

namespace nexcart::http {

class AdminPaymentController : public drogon::HttpController<AdminPaymentController, false> {
public:
    explicit AdminPaymentController(std::shared_ptr<application::payments::PaymentService> payment_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminPaymentController::list_payments, "/api/v1/admin/payments", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminPaymentController::get_payment, "/api/v1/admin/payments/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminPaymentController::verify_payment, "/api/v1/admin/payments/{id}/verify", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void list_payments(const drogon::HttpRequestPtr& request,
                       std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_payment(const drogon::HttpRequestPtr& request,
                     std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void verify_payment(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::payments::PaymentService> payment_service_;
};

}
