#include "nexcart/http/user_controller.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/users/user_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/payload_helpers.h"

namespace nexcart::http {
namespace {

AuthenticatedIdentity require_identity(const drogon::HttpRequestPtr& request) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    return *identity;
}

application::users::CreateAddressInput parse_create_address(const Json::Value& body) {
    application::users::CreateAddressInput input;
    input.label = body.isMember("label") ? required_string_field(body, "label") : std::string{"Home"};
    input.recipient_name = required_string_field(body, "recipient_name");
    input.phone = required_string_field(body, "phone");
    input.address_line_1 = required_string_field(body, "address_line_1");
    input.address_line_2 = optional_string_field(body, "address_line_2");
    input.city = required_string_field(body, "city");
    input.state = optional_string_field(body, "state");
    input.postal_code = required_string_field(body, "postal_code");
    input.country_code = required_string_field(body, "country_code");
    input.is_default = optional_bool_field(body, "is_default", false);
    return input;
}

application::users::UpdateAddressInput parse_update_address(const Json::Value& body) {
    application::users::UpdateAddressInput input;
    if (body.isMember("label")) {
        input.label = required_string_field(body, "label");
    }
    if (body.isMember("recipient_name")) {
        input.recipient_name = required_string_field(body, "recipient_name");
    }
    if (body.isMember("phone")) {
        input.phone = required_string_field(body, "phone");
    }
    if (body.isMember("address_line_1")) {
        input.address_line_1 = required_string_field(body, "address_line_1");
    }
    if (body.isMember("address_line_2")) {
        input.address_line_2 = nullable_string_field(body, "address_line_2");
    }
    if (body.isMember("city")) {
        input.city = required_string_field(body, "city");
    }
    if (body.isMember("state")) {
        input.state = nullable_string_field(body, "state");
    }
    if (body.isMember("postal_code")) {
        input.postal_code = required_string_field(body, "postal_code");
    }
    if (body.isMember("country_code")) {
        input.country_code = required_string_field(body, "country_code");
    }
    if (body.isMember("is_default")) {
        input.is_default = required_bool_field(body, "is_default");
    }
    return input;
}

}

UserController::UserController(std::shared_ptr<application::users::UserService> user_service)
    : user_service_(std::move(user_service)) {}

void UserController::get_profile(const drogon::HttpRequestPtr& request,
                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto user = user_service_->get_profile(identity.user_id, identity.role);
    callback(success_response(user_to_json(user)));
}

void UserController::update_profile(const drogon::HttpRequestPtr& request,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const Json::Value body = require_json_object(request);
    application::users::UpdateProfileInput input;
    if (body.isMember("email")) {
        input.email = required_string_field(body, "email");
    }
    if (body.isMember("full_name")) {
        input.full_name = required_string_field(body, "full_name");
    }
    if (body.isMember("phone")) {
        input.phone = nullable_string_field(body, "phone");
    }
    const auto user = user_service_->update_profile(identity.user_id, identity.role, input);
    callback(success_response(user_to_json(user)));
}

void UserController::list_addresses(const drogon::HttpRequestPtr& request,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto addresses = user_service_->list_addresses(identity.user_id, identity.role);
    Json::Value data{Json::arrayValue};
    for (const auto& address : addresses) {
        data.append(address_to_json(address));
    }
    callback(success_response(data));
}

void UserController::create_address(const drogon::HttpRequestPtr& request,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const Json::Value body = require_json_object(request);
    const auto address = user_service_->create_address(identity.user_id, identity.role, parse_create_address(body));
    callback(success_response(address_to_json(address), drogon::k201Created));
}

void UserController::get_address(const drogon::HttpRequestPtr& request,
                                 std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto address_id = parse_path_id(request, "id");
    const auto address = user_service_->get_address(identity.user_id, identity.role, address_id);
    callback(success_response(address_to_json(address)));
}

void UserController::update_address(const drogon::HttpRequestPtr& request,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto address_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    const auto address =
        user_service_->update_address(identity.user_id, identity.role, address_id, parse_update_address(body));
    callback(success_response(address_to_json(address)));
}

void UserController::delete_address(const drogon::HttpRequestPtr& request,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto address_id = parse_path_id(request, "id");
    user_service_->delete_address(identity.user_id, identity.role, address_id);
    callback(no_content_response());
}

}
