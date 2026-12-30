#include "nexcart/http/category_payload.h"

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

#include "nexcart/application/categories/category_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/categories/category.h"
#include "nexcart/domain/categories/category_query.h"
#include "nexcart/http/payload_helpers.h"

namespace nexcart::http {
namespace {

std::uint64_t parse_parent_id_value(const Json::Value& value, const char* field) {
    std::optional<std::uint64_t> parsed;
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw > 0U) {
            parsed = static_cast<std::uint64_t>(raw);
        }
    } else if (value.isInt64()) {
        const auto raw = value.asInt64();
        if (raw > 0) {
            parsed = static_cast<std::uint64_t>(raw);
        }
    }
    if (!parsed.has_value()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{field, "must be a positive integer or null"}});
    }
    return *parsed;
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

}

Json::Value category_to_json(const domain::categories::Category& category) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(category.id);
    data["parent_id"] = category.parent_id.has_value() ? Json::Value{static_cast<Json::UInt64>(*category.parent_id)}
                                                       : Json::Value{Json::nullValue};
    data["name"] = category.name;
    data["slug"] = category.slug;
    data["description"] =
        category.description.has_value() ? Json::Value{*category.description} : Json::Value{Json::nullValue};
    data["is_active"] = category.is_active;
    data["created_at"] = category.created_at;
    data["updated_at"] = category.updated_at;
    return data;
}

application::categories::CreateCategoryInput parse_create_category(const Json::Value& body) {
    application::categories::CreateCategoryInput input;
    input.name = required_string_field(body, "name");
    input.slug = optional_string_field(body, "slug");
    input.description = optional_string_field(body, "description");
    if (body.isMember("parent_id") && !body["parent_id"].isNull()) {
        input.parent_id = parse_parent_id_value(body["parent_id"], "parent_id");
    }
    input.is_active = optional_bool_field(body, "is_active", true);
    return input;
}

application::categories::UpdateCategoryInput parse_update_category(const Json::Value& body) {
    application::categories::UpdateCategoryInput input;
    if (body.isMember("name")) {
        input.name = required_string_field(body, "name");
    }
    if (body.isMember("slug")) {
        input.slug = required_string_field(body, "slug");
    }
    if (body.isMember("description")) {
        input.description = nullable_string_field(body, "description");
    }
    if (body.isMember("parent_id")) {
        if (body["parent_id"].isNull()) {
            input.parent_id = std::optional<std::uint64_t>{};
        } else {
            input.parent_id = parse_parent_id_value(body["parent_id"], "parent_id");
        }
    }
    if (body.isMember("is_active")) {
        input.is_active = required_bool_field(body, "is_active");
    }
    return input;
}

domain::categories::CategoryListQuery parse_category_list_query(const drogon::HttpRequestPtr& request,
                                                                bool include_active_filter) {
    std::vector<core::ErrorDetail> details;
    domain::categories::CategoryListQuery query;
    query.page = parse_size_parameter(request, "page", 1U, 1U, 1000000U, details);
    query.per_page = parse_size_parameter(request, "per_page", 20U, 1U, 100U, details);

    const std::string& search = request->getParameter("search");
    if (!search.empty()) {
        query.search = search;
    }

    const std::string& parent_id = request->getParameter("parent_id");
    if (!parent_id.empty()) {
        std::uint64_t parsed = 0;
        const auto [ptr, error] = std::from_chars(parent_id.data(), parent_id.data() + parent_id.size(), parsed);
        if (error != std::errc{} || ptr != parent_id.data() + parent_id.size() || parsed == 0) {
            details.push_back({"parent_id", "must be a positive integer"});
        } else {
            query.parent_id = parsed;
        }
    }

    if (include_active_filter) {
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
    }

    const std::string& sort_by = request->getParameter("sort_by");
    if (!sort_by.empty()) {
        const auto parsed_sort = domain::categories::parse_category_sort_field(sort_by);
        if (!parsed_sort.has_value()) {
            details.push_back({"sort_by", "must be one of name, created_at, updated_at"});
        } else {
            query.sort_by = *parsed_sort;
        }
    }

    const std::string& sort_order = request->getParameter("sort_order");
    if (!sort_order.empty()) {
        const auto parsed_order = domain::categories::parse_category_sort_order(sort_order);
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

}
