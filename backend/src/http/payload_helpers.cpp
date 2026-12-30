#include "nexcart/http/payload_helpers.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/users/address.h"
#include "nexcart/domain/users/user.h"

namespace nexcart::http {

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

std::optional<std::optional<std::string>> nullable_string_field(const Json::Value& body, const char* field) {
    if (!body.isMember(field)) {
        return std::nullopt;
    }
    const Json::Value& value = body[field];
    if (value.isNull()) {
        return std::optional<std::string>{};
    }
    if (!value.isString()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{field, "must be a string or null"}});
    }
    return std::optional<std::string>{value.asString()};
}

bool optional_bool_field(const Json::Value& body, const char* field, bool default_value) {
    if (!body.isMember(field) || body[field].isNull()) {
        return default_value;
    }
    const Json::Value& value = body[field];
    if (!value.isBool()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{field, "must be a boolean"}});
    }
    return value.asBool();
}

bool required_bool_field(const Json::Value& body, const char* field) {
    const Json::Value& value = body[field];
    if (!value.isBool()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{field, "must be a boolean"}});
    }
    return value.asBool();
}

std::uint64_t parse_path_id(const drogon::HttpRequestPtr& request, const char* parameter) {
    const std::string& value = request->getParameter(parameter);
    std::uint64_t parsed = 0;
    if (value.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{parameter, "must be a positive integer"}});
    }
    const auto [ptr, error] = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (error != std::errc{} || ptr != value.data() + value.size() || parsed == 0) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{parameter, "must be a positive integer"}});
    }
    return parsed;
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

Json::Value address_to_json(const domain::users::Address& address) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(address.id);
    data["label"] = address.label;
    data["recipient_name"] = address.recipient_name;
    data["phone"] = address.phone;
    data["address_line_1"] = address.address_line_1;
    data["address_line_2"] =
        address.address_line_2.has_value() ? Json::Value{*address.address_line_2} : Json::Value{Json::nullValue};
    data["city"] = address.city;
    data["state"] = address.state.has_value() ? Json::Value{*address.state} : Json::Value{Json::nullValue};
    data["postal_code"] = address.postal_code;
    data["country_code"] = address.country_code;
    data["is_default"] = address.is_default;
    data["created_at"] = address.created_at;
    data["updated_at"] = address.updated_at;
    return data;
}

Json::Value pagination_meta(std::size_t page, std::size_t per_page, std::uint64_t total_items) {
    const std::uint64_t total_pages = total_items == 0U ? 0U
                                                        : (total_items + static_cast<std::uint64_t>(per_page) - 1U) /
                                                              static_cast<std::uint64_t>(per_page);
    Json::Value pagination{Json::objectValue};
    pagination["page"] = static_cast<Json::UInt64>(page);
    pagination["per_page"] = static_cast<Json::UInt64>(per_page);
    pagination["total_items"] = static_cast<Json::UInt64>(total_items);
    pagination["total_pages"] = static_cast<Json::UInt64>(total_pages);

    Json::Value meta{Json::objectValue};
    meta["pagination"] = std::move(pagination);
    return meta;
}

}
