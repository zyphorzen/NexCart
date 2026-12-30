#include "nexcart/http/auth_middleware.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"

namespace nexcart::http {
namespace {

constexpr std::string_view authorization_header = "Authorization";
constexpr std::string_view bearer_prefix = "Bearer ";

}

AuthMiddleware::AuthMiddleware(std::shared_ptr<const domain::auth::TokenService> token_service)
    : token_service_(std::move(token_service)) {}

void AuthMiddleware::invoke(const drogon::HttpRequestPtr& request, drogon::MiddlewareNextCallback&& next_callback,
                            drogon::MiddlewareCallback&& callback) {
    const std::string& authorization = request->getHeader(std::string{authorization_header});
    if (authorization.size() <= bearer_prefix.size() ||
        authorization.compare(0, bearer_prefix.size(), bearer_prefix) != 0) {
        callback(error_response(core::ErrorCode::unauthorized));
        return;
    }

    const std::string token = authorization.substr(bearer_prefix.size());
    const auto claims = token_service_->verify_access_token(token);
    if (!claims.has_value()) {
        callback(error_response(core::ErrorCode::unauthorized));
        return;
    }

    set_authenticated_identity(request, AuthenticatedIdentity{claims->user_id, claims->role});
    next_callback(std::move(callback));
}

}
