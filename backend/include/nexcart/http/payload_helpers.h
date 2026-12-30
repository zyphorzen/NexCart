#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/domain/users/address.h"
#include "nexcart/domain/users/user.h"

namespace nexcart::http {

[[nodiscard]] Json::Value require_json_object(const drogon::HttpRequestPtr& request);
[[nodiscard]] std::string required_string_field(const Json::Value& body, const char* field);
[[nodiscard]] std::optional<std::string> optional_string_field(const Json::Value& body, const char* field);
[[nodiscard]] std::optional<std::optional<std::string>> nullable_string_field(const Json::Value& body,
                                                                              const char* field);
[[nodiscard]] bool optional_bool_field(const Json::Value& body, const char* field, bool default_value);
[[nodiscard]] bool required_bool_field(const Json::Value& body, const char* field);
[[nodiscard]] std::uint64_t parse_path_id(const drogon::HttpRequestPtr& request, const char* parameter);

[[nodiscard]] Json::Value user_to_json(const domain::users::User& user);
[[nodiscard]] Json::Value address_to_json(const domain::users::Address& address);
[[nodiscard]] Json::Value pagination_meta(std::size_t page, std::size_t per_page, std::uint64_t total_items);

}
