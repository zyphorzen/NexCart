#pragma once

#include <memory>

#include <drogon/HttpMiddleware.h>

#include "nexcart/domain/auth/token_service.h"

namespace nexcart::http {

class AuthMiddleware : public drogon::HttpMiddleware<AuthMiddleware, false> {
public:
    explicit AuthMiddleware(std::shared_ptr<const domain::auth::TokenService> token_service);

    void invoke(const drogon::HttpRequestPtr& request, drogon::MiddlewareNextCallback&& next_callback,
                drogon::MiddlewareCallback&& callback) override;

private:
    std::shared_ptr<const domain::auth::TokenService> token_service_;
};

}
