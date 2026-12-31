#include "nexcart/http/order_payload.h"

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

#include "nexcart/application/orders/order_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"

namespace nexcart::http {
namespace {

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

Json::Value shipping_address_to_json(const domain::orders::ShippingAddress& address) {
    Json::Value data{Json::objectValue};
    data["recipient_name"] = address.recipient_name;
    data["phone"] = address.phone;
    data["address_line_1"] = address.address_line_1;
    data["address_line_2"] =
        address.address_line_2.has_value() ? Json::Value{*address.address_line_2} : Json::Value{Json::nullValue};
    data["city"] = address.city;
    data["state"] = address.state.has_value() ? Json::Value{*address.state} : Json::Value{Json::nullValue};
    data["postal_code"] = address.postal_code;
    data["country_code"] = address.country_code;
    return data;
}

Json::Value order_item_to_json(const domain::orders::OrderItem& item) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(item.id);
    data["product_id"] = static_cast<Json::UInt64>(item.product_id);
    data["product_name"] = item.product_name;
    data["product_slug"] = item.product_slug;
    data["product_sku"] = item.product_sku;
    data["unit_price"] = item.unit_price;
    data["quantity"] = static_cast<Json::UInt>(item.quantity);
    data["line_total"] = item.line_total;
    data["created_at"] = item.created_at;
    data["updated_at"] = item.updated_at;
    return data;
}

}

Json::Value order_to_json(const domain::orders::Order& order) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(order.id);
    data["user_id"] = static_cast<Json::UInt64>(order.user_id);
    data["status"] = std::string{domain::orders::to_string(order.status)};
    data["subtotal"] = order.subtotal;
    data["total_amount"] = order.total_amount;
    data["shipping_address"] = shipping_address_to_json(order.shipping_address);
    Json::Value items{Json::arrayValue};
    for (const auto& item : order.items) {
        items.append(order_item_to_json(item));
    }
    data["items"] = std::move(items);
    data["cancelled_at"] =
        order.cancelled_at.has_value() ? Json::Value{*order.cancelled_at} : Json::Value{Json::nullValue};
    data["created_at"] = order.created_at;
    data["updated_at"] = order.updated_at;
    return data;
}

application::orders::CheckoutInput parse_checkout_input(const Json::Value& body) {
    application::orders::CheckoutInput input;
    input.address_id = parse_positive_id_value(body["address_id"], "address_id");
    return input;
}

application::orders::UpdateOrderStatusInput parse_update_order_status_input(const Json::Value& body) {
    application::orders::UpdateOrderStatusInput input;
    const Json::Value& value = body["status"];
    if (!value.isString()) {
        throw core::AppError(core::ErrorCode::validation_failed,
                             std::vector<core::ErrorDetail>{{"status", "must be a string"}});
    }
    const auto parsed = domain::orders::parse_order_status(value.asString());
    if (!parsed.has_value()) {
        throw core::AppError(
            core::ErrorCode::validation_failed,
            std::vector<core::ErrorDetail>{
                {"status", "must be one of pending, confirmed, processing, shipped, delivered, cancelled"}});
    }
    input.status = *parsed;
    return input;
}

domain::orders::OrderListQuery parse_order_list_query(const drogon::HttpRequestPtr& request, bool allow_user_filter) {
    std::vector<core::ErrorDetail> details;
    domain::orders::OrderListQuery query;
    query.page = parse_size_parameter(request, "page", 1U, 1U, 1000000U, details);
    query.per_page = parse_size_parameter(request, "per_page", 20U, 1U, 100U, details);

    const std::string& status = request->getParameter("status");
    if (!status.empty()) {
        const auto parsed_status = domain::orders::parse_order_status(status);
        if (!parsed_status.has_value()) {
            details.push_back(
                {"status", "must be one of pending, confirmed, processing, shipped, delivered, cancelled"});
        } else {
            query.status = *parsed_status;
        }
    }

    if (allow_user_filter) {
        const std::string& user_id = request->getParameter("user_id");
        if (!user_id.empty()) {
            std::uint64_t parsed = 0;
            const auto [ptr, error] = std::from_chars(user_id.data(), user_id.data() + user_id.size(), parsed);
            if (error != std::errc{} || ptr != user_id.data() + user_id.size() || parsed == 0) {
                details.push_back({"user_id", "must be a positive integer"});
            } else {
                query.user_id = parsed;
            }
        }
    }

    const std::string& sort_by = request->getParameter("sort_by");
    if (!sort_by.empty()) {
        const auto parsed_sort = domain::orders::parse_order_sort_field(sort_by);
        if (!parsed_sort.has_value()) {
            details.push_back({"sort_by", "must be one of created_at, updated_at, total_amount"});
        } else {
            query.sort_by = *parsed_sort;
        }
    }

    const std::string& sort_order = request->getParameter("sort_order");
    if (!sort_order.empty()) {
        const auto parsed_order = domain::orders::parse_order_sort_order(sort_order);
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
