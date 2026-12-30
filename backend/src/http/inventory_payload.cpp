#include "nexcart/http/inventory_payload.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/application/inventory/inventory_service.h"
#include "nexcart/core/error.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"
#include "nexcart/http/payload_helpers.h"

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

std::int64_t parse_delta_value(const Json::Value& value) {
    if (value.isInt64()) {
        return value.asInt64();
    }
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
            return static_cast<std::int64_t>(raw);
        }
    }
    throw core::AppError(core::ErrorCode::validation_failed,
                         std::vector<core::ErrorDetail>{{"delta", "must be an integer"}});
}

std::uint32_t parse_threshold_value(const Json::Value& value) {
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw <= static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max())) {
            return static_cast<std::uint32_t>(raw);
        }
    } else if (value.isInt64()) {
        const auto raw = value.asInt64();
        if (raw >= 0 && static_cast<std::uint64_t>(raw) <= std::numeric_limits<std::uint32_t>::max()) {
            return static_cast<std::uint32_t>(raw);
        }
    }
    throw core::AppError(core::ErrorCode::validation_failed,
                         std::vector<core::ErrorDetail>{{"low_stock_threshold", "must be a non-negative integer"}});
}

}

Json::Value inventory_item_to_json(const domain::inventory::InventoryItem& item) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(item.id);
    data["product_id"] = static_cast<Json::UInt64>(item.product_id);
    data["quantity_on_hand"] = static_cast<Json::UInt>(item.quantity_on_hand);
    data["quantity_reserved"] = static_cast<Json::UInt>(item.quantity_reserved);
    data["quantity_available"] = static_cast<Json::UInt>(domain::inventory::quantity_available(item));
    data["low_stock_threshold"] = static_cast<Json::UInt>(item.low_stock_threshold);
    data["is_low_stock"] = domain::inventory::is_low_stock(item);
    data["created_at"] = item.created_at;
    data["updated_at"] = item.updated_at;
    return data;
}

Json::Value inventory_adjustment_to_json(const domain::inventory::InventoryAdjustment& adjustment) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(adjustment.id);
    data["product_id"] = static_cast<Json::UInt64>(adjustment.product_id);
    data["delta"] = static_cast<Json::Int64>(adjustment.delta);
    data["quantity_before"] = static_cast<Json::UInt>(adjustment.quantity_before);
    data["quantity_after"] = static_cast<Json::UInt>(adjustment.quantity_after);
    data["reason"] = adjustment.reason.has_value() ? Json::Value{*adjustment.reason} : Json::Value{Json::nullValue};
    data["created_at"] = adjustment.created_at;
    return data;
}

application::inventory::UpdateInventoryInput parse_update_inventory_input(const Json::Value& body) {
    application::inventory::UpdateInventoryInput input;
    if (body.isMember("low_stock_threshold")) {
        input.low_stock_threshold = parse_threshold_value(body["low_stock_threshold"]);
    }
    return input;
}

application::inventory::AdjustInventoryInput parse_adjust_inventory_input(const Json::Value& body) {
    application::inventory::AdjustInventoryInput input;
    input.delta = parse_delta_value(body["delta"]);
    input.reason = optional_string_field(body, "reason");
    return input;
}

domain::inventory::InventoryListQuery parse_inventory_list_query(const drogon::HttpRequestPtr& request) {
    std::vector<core::ErrorDetail> details;
    domain::inventory::InventoryListQuery query;
    query.page = parse_size_parameter(request, "page", 1U, 1U, 1000000U, details);
    query.per_page = parse_size_parameter(request, "per_page", 20U, 1U, 100U, details);

    const std::string& product_id = request->getParameter("product_id");
    if (!product_id.empty()) {
        std::uint64_t parsed = 0;
        const auto [ptr, error] = std::from_chars(product_id.data(), product_id.data() + product_id.size(), parsed);
        if (error != std::errc{} || ptr != product_id.data() + product_id.size() || parsed == 0) {
            details.push_back({"product_id", "must be a positive integer"});
        } else {
            query.product_id = parsed;
        }
    }

    const std::string& low_stock = request->getParameter("low_stock");
    if (!low_stock.empty()) {
        if (low_stock == "true" || low_stock == "1") {
            query.low_stock = true;
        } else if (low_stock == "false" || low_stock == "0") {
            query.low_stock = false;
        } else {
            details.push_back({"low_stock", "must be true or false"});
        }
    }

    const std::string& sort_by = request->getParameter("sort_by");
    if (!sort_by.empty()) {
        const auto parsed_sort = domain::inventory::parse_inventory_sort_field(sort_by);
        if (!parsed_sort.has_value()) {
            details.push_back(
                {"sort_by", "must be one of product_id, quantity_on_hand, quantity_available, updated_at"});
        } else {
            query.sort_by = *parsed_sort;
        }
    }

    const std::string& sort_order = request->getParameter("sort_order");
    if (!sort_order.empty()) {
        const auto parsed_order = domain::inventory::parse_inventory_sort_order(sort_order);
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

domain::inventory::InventoryAdjustmentListQuery
parse_inventory_adjustment_list_query(const drogon::HttpRequestPtr& request) {
    std::vector<core::ErrorDetail> details;
    domain::inventory::InventoryAdjustmentListQuery query;
    query.page = parse_size_parameter(request, "page", 1U, 1U, 1000000U, details);
    query.per_page = parse_size_parameter(request, "per_page", 20U, 1U, 100U, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return query;
}

}
