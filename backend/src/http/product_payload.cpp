#include "nexcart/http/product_payload.h"

#include <charconv>
#include <cmath>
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

#include "nexcart/application/products/product_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"
#include "nexcart/http/payload_helpers.h"

namespace nexcart::http {
namespace {

constexpr std::uint64_t maximum_price_integer = 9999999999ULL;
constexpr std::uint64_t maximum_price_cents = 999999999999ULL;
constexpr std::uint32_t maximum_image_sort_order = 10000;
constexpr const char* price_validation_message =
    "must be a non-negative decimal amount up to 9999999999.99 with at most 2 decimal places";

std::string format_price_cents(std::uint64_t cents) {
    const std::uint64_t whole = cents / 100U;
    const std::uint64_t fraction = cents % 100U;
    std::string formatted = std::to_string(whole) + ".";
    if (fraction < 10U) {
        formatted.push_back('0');
    }
    formatted += std::to_string(fraction);
    return formatted;
}

[[noreturn]] void throw_price_validation_error(const char* field) {
    throw core::AppError(core::ErrorCode::validation_failed,
                         std::vector<core::ErrorDetail>{{field, price_validation_message}});
}

std::string parse_price_value(const Json::Value& value, const char* field) {
    if (value.isString()) {
        return value.asString();
    }
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw > maximum_price_integer) {
            throw_price_validation_error(field);
        }
        return std::to_string(static_cast<std::uint64_t>(raw));
    }
    if (value.isInt64()) {
        const auto raw = value.asInt64();
        if (raw < 0 || static_cast<std::uint64_t>(raw) > maximum_price_integer) {
            throw_price_validation_error(field);
        }
        return std::to_string(static_cast<std::uint64_t>(raw));
    }
    if (value.isDouble()) {
        const double raw = value.asDouble();
        if (!std::isfinite(raw) || raw < 0.0) {
            throw_price_validation_error(field);
        }
        const long double scaled = static_cast<long double>(raw) * 100.0L;
        if (scaled > static_cast<long double>(maximum_price_cents) + 0.001L) {
            throw_price_validation_error(field);
        }
        const long long rounded = std::llround(scaled);
        if (rounded < 0 || static_cast<std::uint64_t>(rounded) > maximum_price_cents ||
            std::abs(scaled - static_cast<long double>(rounded)) > 0.001L) {
            throw_price_validation_error(field);
        }
        return format_price_cents(static_cast<std::uint64_t>(rounded));
    }
    throw_price_validation_error(field);
}

std::uint64_t parse_positive_id_value(const Json::Value& value, const char* field) {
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
                             std::vector<core::ErrorDetail>{{field, "must be a positive integer"}});
    }
    return *parsed;
}

std::uint32_t parse_image_sort_order(const Json::Value& value, std::string_view field) {
    std::optional<std::uint32_t> parsed;
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw <= maximum_image_sort_order) {
            parsed = static_cast<std::uint32_t>(raw);
        }
    } else if (value.isInt64()) {
        const auto raw = value.asInt64();
        if (raw >= 0 && static_cast<std::uint64_t>(raw) <= maximum_image_sort_order) {
            parsed = static_cast<std::uint32_t>(raw);
        }
    }
    if (!parsed.has_value()) {
        throw core::AppError(
            core::ErrorCode::validation_failed,
            std::vector<core::ErrorDetail>{{std::string{field}, "must be an integer between 0 and 10000"}});
    }
    return *parsed;
}

std::vector<application::products::ProductImageInput> parse_product_images(const Json::Value& value) {
    if (!value.isArray()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"images", "must be an array"}});
    }
    std::vector<application::products::ProductImageInput> images;
    for (Json::ArrayIndex index = 0; index < value.size(); ++index) {
        const Json::Value& item = value[index];
        const std::string prefix = "images[" + std::to_string(index) + "].";
        if (!item.isObject()) {
            throw core::AppError(core::ErrorCode::validation_failed,
                                 std::vector<core::ErrorDetail>{{prefix + "url", "must be an image object"}});
        }
        if (!item.isMember("url") || !item["url"].isString()) {
            throw core::AppError(core::ErrorCode::validation_failed,
                                 std::vector<core::ErrorDetail>{{prefix + "url", "must be a string"}});
        }
        application::products::ProductImageInput image;
        image.url = item["url"].asString();
        if (item.isMember("alt_text") && !item["alt_text"].isNull()) {
            if (!item["alt_text"].isString()) {
                throw core::AppError(core::ErrorCode::validation_failed,
                                     std::vector<core::ErrorDetail>{{prefix + "alt_text", "must be a string or null"}});
            }
            image.alt_text = item["alt_text"].asString();
        }
        if (item.isMember("sort_order") && !item["sort_order"].isNull()) {
            image.sort_order = parse_image_sort_order(item["sort_order"], prefix + "sort_order");
        }
        images.push_back(std::move(image));
    }
    return images;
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

Json::Value product_image_to_json(const domain::products::ProductImage& image) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(image.id);
    data["url"] = image.url;
    data["alt_text"] = image.alt_text.has_value() ? Json::Value{*image.alt_text} : Json::Value{Json::nullValue};
    data["sort_order"] = static_cast<Json::UInt>(image.sort_order);
    data["created_at"] = image.created_at;
    data["updated_at"] = image.updated_at;
    return data;
}

Json::Value product_to_json(const domain::products::Product& product) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(product.id);
    data["category_id"] = static_cast<Json::UInt64>(product.category_id);
    data["name"] = product.name;
    data["slug"] = product.slug;
    data["sku"] = product.sku;
    data["description"] =
        product.description.has_value() ? Json::Value{*product.description} : Json::Value{Json::nullValue};
    data["price"] = product.price;
    data["is_active"] = product.is_active;
    Json::Value images{Json::arrayValue};
    for (const auto& image : product.images) {
        images.append(product_image_to_json(image));
    }
    data["images"] = std::move(images);
    data["created_at"] = product.created_at;
    data["updated_at"] = product.updated_at;
    return data;
}

application::products::CreateProductInput parse_create_product(const Json::Value& body) {
    application::products::CreateProductInput input;
    input.category_id = parse_positive_id_value(body["category_id"], "category_id");
    input.name = required_string_field(body, "name");
    input.slug = optional_string_field(body, "slug");
    input.sku = required_string_field(body, "sku");
    input.description = optional_string_field(body, "description");
    input.price = parse_price_value(body["price"], "price");
    input.is_active = optional_bool_field(body, "is_active", true);
    if (body.isMember("images")) {
        input.images = parse_product_images(body["images"]);
    }
    return input;
}

application::products::UpdateProductInput parse_update_product(const Json::Value& body) {
    application::products::UpdateProductInput input;
    if (body.isMember("category_id")) {
        input.category_id = parse_positive_id_value(body["category_id"], "category_id");
    }
    if (body.isMember("name")) {
        input.name = required_string_field(body, "name");
    }
    if (body.isMember("slug")) {
        input.slug = required_string_field(body, "slug");
    }
    if (body.isMember("sku")) {
        input.sku = required_string_field(body, "sku");
    }
    if (body.isMember("description")) {
        input.description = nullable_string_field(body, "description");
    }
    if (body.isMember("price")) {
        input.price = parse_price_value(body["price"], "price");
    }
    if (body.isMember("is_active")) {
        input.is_active = required_bool_field(body, "is_active");
    }
    if (body.isMember("images")) {
        input.images = parse_product_images(body["images"]);
    }
    return input;
}

domain::products::ProductListQuery parse_product_list_query(const drogon::HttpRequestPtr& request,
                                                            bool include_active_filter) {
    std::vector<core::ErrorDetail> details;
    domain::products::ProductListQuery query;
    query.page = parse_size_parameter(request, "page", 1U, 1U, 1000000U, details);
    query.per_page = parse_size_parameter(request, "per_page", 20U, 1U, 100U, details);

    const std::string& search = request->getParameter("search");
    if (!search.empty()) {
        query.search = search;
    }

    const std::string& category_id = request->getParameter("category_id");
    if (!category_id.empty()) {
        std::uint64_t parsed = 0;
        const auto [ptr, error] = std::from_chars(category_id.data(), category_id.data() + category_id.size(), parsed);
        if (error != std::errc{} || ptr != category_id.data() + category_id.size() || parsed == 0) {
            details.push_back({"category_id", "must be a positive integer"});
        } else {
            query.category_id = parsed;
        }
    }

    const std::string& min_price = request->getParameter("min_price");
    if (!min_price.empty()) {
        query.min_price = min_price;
    }

    const std::string& max_price = request->getParameter("max_price");
    if (!max_price.empty()) {
        query.max_price = max_price;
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
        const auto parsed_sort = domain::products::parse_product_sort_field(sort_by);
        if (!parsed_sort.has_value()) {
            details.push_back({"sort_by", "must be one of name, price, created_at, updated_at"});
        } else {
            query.sort_by = *parsed_sort;
        }
    }

    const std::string& sort_order = request->getParameter("sort_order");
    if (!sort_order.empty()) {
        const auto parsed_order = domain::products::parse_product_sort_order(sort_order);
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
