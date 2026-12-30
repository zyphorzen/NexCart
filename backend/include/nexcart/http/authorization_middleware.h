#pragma once

#include <memory>

#include <drogon/HttpMiddleware.h>

#include "nexcart/application/authorization/authorization_service.h"

namespace nexcart::http {

class AdminAuthorizationMiddleware : public drogon::HttpMiddleware<AdminAuthorizationMiddleware, false> {
public:
    explicit AdminAuthorizationMiddleware(
        std::shared_ptr<application::authorization::AuthorizationService> authorization_service);

    void invoke(const drogon::HttpRequestPtr& request, drogon::MiddlewareNextCallback&& next_callback,
                drogon::MiddlewareCallback&& callback) override;

private:
    std::shared_ptr<application::authorization::AuthorizationService> authorization_service_;
};

class CustomerAuthorizationMiddleware : public drogon::HttpMiddleware<CustomerAuthorizationMiddleware, false> {
public:
    explicit CustomerAuthorizationMiddleware(
        std::shared_ptr<application::authorization::AuthorizationService> authorization_service);

    void invoke(const drogon::HttpRequestPtr& request, drogon::MiddlewareNextCallback&& next_callback,
                drogon::MiddlewareCallback&& callback) override;

private:
    std::shared_ptr<application::authorization::AuthorizationService> authorization_service_;
};

}
