#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/error_handler.h"

namespace {

using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::core::ErrorDetail;

Json::Value object_data() {
    Json::Value data{Json::objectValue};
    data["id"] = 42;
    return data;
}

}

TEST(ApiResponseTest, SuccessResponseUsesTheSuccessEnvelope) {
    const auto response = nexcart::http::success_response(object_data());

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k200OK);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_TRUE((*body)["success"].asBool());
    EXPECT_EQ((*body)["data"]["id"].asInt(), 42);
    EXPECT_FALSE(body->isMember("meta"));
}

TEST(ApiResponseTest, SuccessResponseSupportsMetaAndExplicitStatus) {
    Json::Value meta{Json::objectValue};
    meta["page"] = 2;

    const auto response = nexcart::http::success_response(object_data(), meta, drogon::k201Created);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k201Created);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_TRUE((*body)["success"].asBool());
    EXPECT_EQ((*body)["meta"]["page"].asInt(), 2);
}

TEST(ApiResponseTest, ErrorResponseUsesTheErrorEnvelope) {
    const AppError error{ErrorCode::validation_failed, std::vector<ErrorDetail>{{"email", "must be valid"}}};

    const auto response = nexcart::http::error_response(error);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k422UnprocessableEntity);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_FALSE((*body)["success"].asBool());
    EXPECT_EQ((*body)["error"]["code"].asString(), "validation_failed");
    EXPECT_EQ((*body)["error"]["message"].asString(), nexcart::core::default_message(ErrorCode::validation_failed));
    ASSERT_TRUE((*body)["error"]["details"].isArray());
    ASSERT_EQ((*body)["error"]["details"].size(), 1U);
    EXPECT_EQ((*body)["error"]["details"][0]["field"].asString(), "email");
    EXPECT_EQ((*body)["error"]["details"][0]["message"].asString(), "must be valid");
}

TEST(ApiResponseTest, ErrorResponseOmitsDetailsWhenNoneExist) {
    const auto response = nexcart::http::error_response(ErrorCode::conflict, "Email is already registered");

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k409Conflict);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_EQ((*body)["error"]["code"].asString(), "conflict");
    EXPECT_EQ((*body)["error"]["message"].asString(), "Email is already registered");
    EXPECT_FALSE((*body)["error"].isMember("details"));
}

TEST(ApiResponseTest, ErrorResponseSanitizesInternalErrors) {
    const AppError error{ErrorCode::internal_error, "database credentials leaked",
                         std::vector<ErrorDetail>{{"internal", "details"}}};

    const auto response = nexcart::http::error_response(error);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k500InternalServerError);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_EQ((*body)["error"]["code"].asString(), "internal_error");
    EXPECT_EQ((*body)["error"]["message"].asString(), nexcart::core::default_message(ErrorCode::internal_error));
    EXPECT_FALSE((*body)["error"].isMember("details"));
    EXPECT_EQ(body->toStyledString().find("database credentials leaked"), std::string::npos);
}

TEST(ApiResponseTest, ErrorCodesMapToExpectedHttpStatuses) {
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::bad_request), drogon::k400BadRequest);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::validation_failed), drogon::k422UnprocessableEntity);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::unauthorized), drogon::k401Unauthorized);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::forbidden), drogon::k403Forbidden);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::not_found), drogon::k404NotFound);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::method_not_allowed), drogon::k405MethodNotAllowed);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::conflict), drogon::k409Conflict);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::rate_limited), drogon::k429TooManyRequests);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::internal_error), drogon::k500InternalServerError);
    EXPECT_EQ(nexcart::http::http_status_for(ErrorCode::service_unavailable), drogon::k503ServiceUnavailable);
}

TEST(ApiResponseTest, FrameworkStatusesMapToStableErrorCodes) {
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k400BadRequest), ErrorCode::bad_request);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k401Unauthorized), ErrorCode::unauthorized);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k403Forbidden), ErrorCode::forbidden);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k404NotFound), ErrorCode::not_found);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k405MethodNotAllowed), ErrorCode::method_not_allowed);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k409Conflict), ErrorCode::conflict);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k422UnprocessableEntity), ErrorCode::validation_failed);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k429TooManyRequests), ErrorCode::rate_limited);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k500InternalServerError), ErrorCode::internal_error);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k503ServiceUnavailable), ErrorCode::service_unavailable);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k418ImATeapot), ErrorCode::bad_request);
    EXPECT_EQ(nexcart::http::error_code_for_status(drogon::k502BadGateway), ErrorCode::internal_error);
}

TEST(ApiResponseTest, ExceptionResponseMapsApplicationErrors) {
    const AppError error{ErrorCode::forbidden, "Admin role required"};

    const auto response = nexcart::http::exception_response(error);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k403Forbidden);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_EQ((*body)["error"]["code"].asString(), "forbidden");
    EXPECT_EQ((*body)["error"]["message"].asString(), "Admin role required");
}

TEST(ApiResponseTest, ExceptionResponseHidesUnexpectedErrorDetails) {
    const std::runtime_error error{"database credentials leaked"};

    const auto response = nexcart::http::exception_response(error);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k500InternalServerError);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_EQ((*body)["error"]["code"].asString(), "internal_error");
    EXPECT_EQ((*body)["error"]["message"].asString(), "An unexpected error occurred.");
    EXPECT_EQ(body->toStyledString().find("database credentials leaked"), std::string::npos);
}

TEST(ApiResponseTest, ExceptionResponseHidesInternalApplicationErrorMessages) {
    const AppError error{ErrorCode::internal_error, "sensitive internal detail"};

    const auto response = nexcart::http::exception_response(error);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k500InternalServerError);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_EQ((*body)["error"]["message"].asString(), "An unexpected error occurred.");
    EXPECT_EQ(body->toStyledString().find("sensitive internal detail"), std::string::npos);
}

TEST(ApiResponseTest, BuildsNoContentResponse) {
    const auto response = nexcart::http::no_content_response();

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k204NoContent);
    EXPECT_TRUE(response->body().empty());
}

TEST(ApiResponseTest, FrameworkErrorsUseTheErrorEnvelope) {
    const auto response = nexcart::http::framework_error_response(drogon::k404NotFound);

    ASSERT_NE(response, nullptr);
    EXPECT_EQ(response->getStatusCode(), drogon::k404NotFound);

    const auto body = response->getJsonObject();
    ASSERT_NE(body, nullptr);
    EXPECT_FALSE((*body)["success"].asBool());
    EXPECT_EQ((*body)["error"]["code"].asString(), "not_found");
    EXPECT_EQ((*body)["error"]["message"].asString(), nexcart::core::default_message(ErrorCode::not_found));
}
