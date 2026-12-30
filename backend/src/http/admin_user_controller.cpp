#include "nexcart/http/admin_user_controller.h"

#include <charconv>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/users/user_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/authorization/role.h"
#include "nexcart/domain/users/user_query.h"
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

std::size_t parse_size_parameter(const drogon::HttpRequestPtr& request, const char* name, std::size_t default_value,
                                 std::size_t minimum, std::size_t maximum, std::vector<core::ErrorDetail>& details) {
    const std::string& value = request->getParameter(name);
    if (value.empty()) {
        return default_value;
    }
    std::size_t parsed = 0;
    const auto [ptr, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (error != std::errc{} || ptr != value.data() + value.size() || parsed < minimum || parsed > maximum) {
        details.push_back(
            {std::string{name}, "must be between " + std::to_string(minimum) + " and " + std::to_string(maximum)});
        return default_value;
    }
    return parsed;
}

domain::users::UserListQuery parse_list_query(const drogon::HttpRequestPtr& request) {
    std::vector<core::ErrorDetail> details;
    domain::users::UserListQuery query;
    query.page = parse_size_parameter(request, "page", 1U, 1U, 1000000U, details);
    query.per_page = parse_size_parameter(request, "per_page", 20U, 1U, 100U, details);

    const std::string& search = request->getParameter("search");
    if (!search.empty()) {
        query.search = search;
    }

    const std::string& role = request->getParameter("role");
    if (!role.empty()) {
        const auto parsed_role = domain::authorization::parse_role(role);
        if (!parsed_role.has_value()) {
            details.push_back({"role", "must be either customer or admin"});
        } else {
            query.role_name = std::string{domain::authorization::to_string(*parsed_role)};
        }
    }

    const std::string& is_active = request->getParameter("is_active");
    if (!is_active.empty()) {
        if (is_active == "true" || is_active == "1") {
            query.is_active = true;
        } else if (is_active == "false" || is_active == "0") {
            query.is_active = false;
        } else {
            details.push_back({"is_active", "must be true or false"});
        }
    }

    const std::string& sort_by = request->getParameter("sort_by");
    if (!sort_by.empty()) {
        const auto parsed_sort = domain::users::parse_user_sort_field(sort_by);
        if (!parsed_sort.has_value()) {
            details.push_back({"sort_by", "must be one of created_at, updated_at, email, full_name"});
        } else {
            query.sort_by = *parsed_sort;
        }
    }

    const std::string& sort_order = request->getParameter("sort_order");
    if (!sort_order.empty()) {
        const auto parsed_order = domain::users::parse_sort_order(sort_order);
        if (!parsed_order.has_value()) {
            details.push_back({"sort_order", "must be either asc or desc"});
        } else {
            query.sort_order = *parsed_order;
        }
    }

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return query;
}

void apply_optional_user_fields(const Json::Value& body, application::users::AdminUpdateUserInput& input) {
    if (body.isMember("email")) {
        input.email = required_string_field(body, "email");
    }
    if (body.isMember("full_name")) {
        input.full_name = required_string_field(body, "full_name");
    }
    if (body.isMember("phone")) {
        input.phone = nullable_string_field(body, "phone");
    }
    if (body.isMember("role")) {
        input.role = required_string_field(body, "role");
    }
    if (body.isMember("is_active")) {
        input.is_active = required_bool_field(body, "is_active");
    }
}

}

AdminUserController::AdminUserController(std::shared_ptr<application::users::UserService> user_service)
    : user_service_(std::move(user_service)) {}

void AdminUserController::list_users(const drogon::HttpRequestPtr& request,
                                     std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_list_query(request);
    const auto result = user_service_->list_users(identity.role, query);

    Json::Value data{Json::arrayValue};
    for (const auto& user : result.users) {
        data.append(user_to_json(user));
    }
    const Json::Value meta = pagination_meta(query.page, query.per_page, result.total_items);
    callback(success_response(data, meta));
}

void AdminUserController::get_user(const drogon::HttpRequestPtr& request,
                                   std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto user_id = parse_path_id(request, "id");
    const auto user = user_service_->get_user(identity.role, user_id);
    callback(success_response(user_to_json(user)));
}

void AdminUserController::update_user(const drogon::HttpRequestPtr& request,
                                      std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto user_id = parse_path_id(request, "id");
    const Json::Value body = require_json_object(request);
    application::users::AdminUpdateUserInput input;
    apply_optional_user_fields(body, input);
    const auto user = user_service_->update_user(identity.user_id, identity.role, user_id, input);
    callback(success_response(user_to_json(user)));
}

}
