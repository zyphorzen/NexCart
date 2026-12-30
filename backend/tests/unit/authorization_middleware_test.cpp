#include <gtest/gtest.h>

#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/authorization_middleware.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::http::AdminAuthorizationMiddleware;
using nexcart::http::AuthenticatedIdentity;
using nexcart::http::CustomerAuthorizationMiddleware;
using nexcart::http::set_authenticated_identity;

struct MiddlewareResult {
    bool next_called{false};
    drogon::HttpResponsePtr response;
};

template <typename Middleware>
MiddlewareResult invoke_middleware(Middleware& middleware, const drogon::HttpRequestPtr& request) {
    MiddlewareResult result;
    drogon::MiddlewareNextCallback next_callback = [&result](drogon::MiddlewareCallback&& callback) {
        result.next_called = true;
        callback(drogon::HttpResponse::newHttpResponse());
    };
    drogon::MiddlewareCallback callback = [&result](const drogon::HttpResponsePtr& response) {
        result.response = response;
    };
    middleware.invoke(request, std::move(next_callback), std::move(callback));
    return result;
}

drogon::HttpRequestPtr request_with_role(const char* role) {
    auto request = drogon::HttpRequest::newHttpRequest();
    set_authenticated_identity(request, AuthenticatedIdentity{7, role});
    return request;
}

}

TEST(AuthorizationMiddlewareTest, AdminMiddlewareAllowsAdminRequests) {
    auto service = std::make_shared<AuthorizationService>();
    AdminAuthorizationMiddleware middleware{service};
    const auto request = request_with_role("admin");

    const auto result = invoke_middleware(middleware, request);

    EXPECT_TRUE(result.next_called);
    ASSERT_NE(result.response, nullptr);
    EXPECT_EQ(result.response->getStatusCode(), drogon::k200OK);
}

TEST(AuthorizationMiddlewareTest, AdminMiddlewareRejectsCustomerWithForbiddenEnvelope) {
    auto service = std::make_shared<AuthorizationService>();
    AdminAuthorizationMiddleware middleware{service};
    const auto request = request_with_role("customer");

    const auto result = invoke_middleware(middleware, request);

    EXPECT_FALSE(result.next_called);
    ASSERT_NE(result.response, nullptr);
    EXPECT_EQ(result.response->getStatusCode(), drogon::k403Forbidden);
    const auto body = result.response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_FALSE((*body)["success"].asBool());
    EXPECT_EQ((*body)["error"]["code"].asString(), "forbidden");
}

TEST(AuthorizationMiddlewareTest, AdminMiddlewareRejectsMissingIdentity) {
    auto service = std::make_shared<AuthorizationService>();
    AdminAuthorizationMiddleware middleware{service};
    const auto request = drogon::HttpRequest::newHttpRequest();

    const auto result = invoke_middleware(middleware, request);

    EXPECT_FALSE(result.next_called);
    ASSERT_NE(result.response, nullptr);
    EXPECT_EQ(result.response->getStatusCode(), drogon::k401Unauthorized);
}

TEST(AuthorizationMiddlewareTest, CustomerMiddlewareAllowsCustomerRequests) {
    auto service = std::make_shared<AuthorizationService>();
    CustomerAuthorizationMiddleware middleware{service};
    const auto request = request_with_role("customer");

    const auto result = invoke_middleware(middleware, request);

    EXPECT_TRUE(result.next_called);
    ASSERT_NE(result.response, nullptr);
    EXPECT_EQ(result.response->getStatusCode(), drogon::k200OK);
}

TEST(AuthorizationMiddlewareTest, CustomerMiddlewareRejectsAdminWithForbiddenEnvelope) {
    auto service = std::make_shared<AuthorizationService>();
    CustomerAuthorizationMiddleware middleware{service};
    const auto request = request_with_role("admin");

    const auto result = invoke_middleware(middleware, request);

    EXPECT_FALSE(result.next_called);
    ASSERT_NE(result.response, nullptr);
    EXPECT_EQ(result.response->getStatusCode(), drogon::k403Forbidden);
    const auto body = result.response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_EQ((*body)["error"]["code"].asString(), "forbidden");
}

TEST(AuthorizationMiddlewareTest, CustomerMiddlewareRejectsUnknownRole) {
    auto service = std::make_shared<AuthorizationService>();
    CustomerAuthorizationMiddleware middleware{service};
    const auto request = request_with_role("guest");

    const auto result = invoke_middleware(middleware, request);

    EXPECT_FALSE(result.next_called);
    ASSERT_NE(result.response, nullptr);
    EXPECT_EQ(result.response->getStatusCode(), drogon::k403Forbidden);
}
