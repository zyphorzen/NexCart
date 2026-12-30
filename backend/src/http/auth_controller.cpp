#include "nexcart/http/auth_controller.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"

namespace nexcart::http {
namespace {

Json::Value require_json_object(const drogon::HttpRequestPtr& request) {
    const auto body = request->getJsonObject();
    if (body == nullptr || !body->isObject()) {
        throw core::AppError(core::ErrorCode::bad_request);
    }
    return *body;
}

std::string required_string_field(const Json::Value& body, const char* field) {
    const Json::Value& value = body[field];
    if (!value.isString()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{field, "must be a string"}});
    }
    return value.asString();
}

std::optional<std::string> optional_string_field(const Json::Value& body, const char* field) {
    if (!body.isMember(field) || body[field].isNull()) {
        return std::nullopt;
    }
    const Json::Value& value = body[field];
    if (!value.isString()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{field, "must be a string"}});
    }
    return value.asString();
}

Json::Value user_to_json(const domain::users::User& user) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(user.id);
    data["email"] = user.email;
    data["full_name"] = user.full_name;
    data["phone"] = user.phone.has_value() ? Json::Value{*user.phone} : Json::Value{Json::nullValue};
    data["role"] = user.role_name;
    data["is_active"] = user.is_active;
    data["email_verified_at"] =
        user.email_verified_at.has_value() ? Json::Value{*user.email_verified_at} : Json::Value{Json::nullValue};
    data["created_at"] = user.created_at;
    data["updated_at"] = user.updated_at;
    return data;
}

Json::Value tokens_to_json(const application::auth::AuthTokens& tokens) {
    Json::Value data{Json::objectValue};
    data["token_type"] = tokens.token_type;
    data["access_token"] = tokens.access_token;
    data["refresh_token"] = tokens.refresh_token;
    data["expires_in"] = static_cast<Json::Int64>(tokens.expires_in);
    return data;
}

Json::Value session_to_json(const application::auth::AuthSession& session) {
    Json::Value data = tokens_to_json(session.tokens);
    data["user"] = user_to_json(session.user);
    return data;
}

}

AuthController::AuthController(std::shared_ptr<application::auth::AuthService> auth_service)
    : auth_service_(std::move(auth_service)) {}

void AuthController::register_account(const drogon::HttpRequestPtr& request,
                                      std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const Json::Value body = require_json_object(request);
    application::auth::RegisterInput input{
        required_string_field(body, "email"),
        required_string_field(body, "password"),
        required_string_field(body, "full_name"),
        optional_string_field(body, "phone"),
    };
    const auto session = auth_service_->register_account(input);
    callback(success_response(session_to_json(session), drogon::k201Created));
}

void AuthController::login(const drogon::HttpRequestPtr& request,
                           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const Json::Value body = require_json_object(request);
    application::auth::LoginInput input{
        required_string_field(body, "email"),
        required_string_field(body, "password"),
    };
    const auto session = auth_service_->login(input);
    callback(success_response(session_to_json(session)));
}

void AuthController::refresh(const drogon::HttpRequestPtr& request,
                             std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const Json::Value body = require_json_object(request);
    const auto tokens = auth_service_->refresh(required_string_field(body, "refresh_token"));
    callback(success_response(tokens_to_json(tokens)));
}

void AuthController::logout(const drogon::HttpRequestPtr& request,
                            std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    const Json::Value body = require_json_object(request);
    auth_service_->logout(identity->user_id, required_string_field(body, "refresh_token"));
    callback(no_content_response());
}

void AuthController::current_user(const drogon::HttpRequestPtr& request,
                                  std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    const auto user = auth_service_->current_user(identity->user_id);
    callback(success_response(user_to_json(user)));
}

}
