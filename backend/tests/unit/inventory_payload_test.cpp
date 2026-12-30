#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/inventory/inventory_adjustment.h"
#include "nexcart/domain/inventory/inventory_item.h"
#include "nexcart/domain/inventory/inventory_query.h"
#include "nexcart/http/inventory_payload.h"

namespace {

using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::inventory::InventoryAdjustment;
using nexcart::domain::inventory::InventoryAdjustmentListQuery;
using nexcart::domain::inventory::InventoryItem;
using nexcart::domain::inventory::InventoryListQuery;
using nexcart::domain::inventory::InventorySortField;
using nexcart::domain::inventory::InventorySortOrder;
using nexcart::http::inventory_adjustment_to_json;
using nexcart::http::inventory_item_to_json;
using nexcart::http::parse_adjust_inventory_input;
using nexcart::http::parse_inventory_adjustment_list_query;
using nexcart::http::parse_inventory_list_query;
using nexcart::http::parse_update_inventory_input;

Json::Value parse_json(const char* text) {
    Json::CharReaderBuilder builder;
    builder["collectComments"] = false;
    Json::Value root;
    std::string errors;
    const auto reader = std::unique_ptr<Json::CharReader>{builder.newCharReader()};
    const bool parsed = reader->parse(text, text + std::char_traits<char>::length(text), &root, &errors);
    if (!parsed) {
        throw std::runtime_error(errors);
    }
    return root;
}

drogon::HttpRequestPtr request_with_parameters(const std::vector<std::pair<std::string, std::string>>& parameters) {
    auto request = drogon::HttpRequest::newHttpRequest();
    for (const auto& [key, value] : parameters) {
        request->setParameter(key, value);
    }
    return request;
}

}

TEST(InventoryPayloadTest, SerializesInventoryItemAndAdjustment) {
    InventoryItem item;
    item.id = 4;
    item.product_id = 9;
    item.quantity_on_hand = 12;
    item.quantity_reserved = 4;
    item.low_stock_threshold = 8;
    item.created_at = "2026-01-01 00:00:00";
    item.updated_at = "2026-01-02 00:00:00";

    const Json::Value json = inventory_item_to_json(item);
    EXPECT_EQ(json["id"].asUInt64(), 4U);
    EXPECT_EQ(json["product_id"].asUInt64(), 9U);
    EXPECT_EQ(json["quantity_on_hand"].asUInt(), 12U);
    EXPECT_EQ(json["quantity_reserved"].asUInt(), 4U);
    EXPECT_EQ(json["quantity_available"].asUInt(), 8U);
    EXPECT_EQ(json["low_stock_threshold"].asUInt(), 8U);
    EXPECT_TRUE(json["is_low_stock"].asBool());
    EXPECT_EQ(json["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["updated_at"].asString(), "2026-01-02 00:00:00");

    item.quantity_reserved = 2;
    item.low_stock_threshold = 1;
    const Json::Value healthy = inventory_item_to_json(item);
    EXPECT_EQ(healthy["quantity_available"].asUInt(), 10U);
    EXPECT_FALSE(healthy["is_low_stock"].asBool());

    InventoryAdjustment adjustment;
    adjustment.id = 3;
    adjustment.product_id = 9;
    adjustment.delta = -5;
    adjustment.quantity_before = 12;
    adjustment.quantity_after = 7;
    adjustment.reason = "Damaged stock";
    adjustment.created_at = "2026-01-03 00:00:00";

    const Json::Value adjustment_json = inventory_adjustment_to_json(adjustment);
    EXPECT_EQ(adjustment_json["id"].asUInt64(), 3U);
    EXPECT_EQ(adjustment_json["product_id"].asUInt64(), 9U);
    EXPECT_EQ(adjustment_json["delta"].asInt64(), -5);
    EXPECT_EQ(adjustment_json["quantity_before"].asUInt(), 12U);
    EXPECT_EQ(adjustment_json["quantity_after"].asUInt(), 7U);
    EXPECT_EQ(adjustment_json["reason"].asString(), "Damaged stock");
    EXPECT_EQ(adjustment_json["created_at"].asString(), "2026-01-03 00:00:00");

    adjustment.reason = std::nullopt;
    const Json::Value without_reason = inventory_adjustment_to_json(adjustment);
    EXPECT_TRUE(without_reason["reason"].isNull());
}

TEST(InventoryPayloadTest, ParsesInventoryUpdateAndAdjustmentPayloads) {
    const auto update = parse_update_inventory_input(parse_json(R"({"low_stock_threshold": 10})"));
    ASSERT_TRUE(update.low_stock_threshold.has_value());
    EXPECT_EQ(*update.low_stock_threshold, 10U);

    const auto empty_update = parse_update_inventory_input(parse_json(R"({})"));
    EXPECT_FALSE(empty_update.low_stock_threshold.has_value());

    const auto adjustment = parse_adjust_inventory_input(parse_json(R"({"delta": -3, "reason": " Damaged "})"));
    EXPECT_EQ(adjustment.delta, -3);
    ASSERT_TRUE(adjustment.reason.has_value());
    EXPECT_EQ(*adjustment.reason, " Damaged ");

    const auto positive = parse_adjust_inventory_input(parse_json(R"({"delta": 25})"));
    EXPECT_EQ(positive.delta, 25);
    EXPECT_FALSE(positive.reason.has_value());

    const auto null_reason = parse_adjust_inventory_input(parse_json(R"({"delta": 1, "reason": null})"));
    EXPECT_EQ(null_reason.delta, 1);
    EXPECT_FALSE(null_reason.reason.has_value());

    const auto expect_field = [](auto&& parser, const char* body, const char* field) {
        try {
            [[maybe_unused]] const auto ignored = parser(parse_json(body));
            FAIL() << "expected validation failure for " << field;
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::validation_failed);
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, field);
        }
    };

    expect_field(parse_update_inventory_input, R"({"low_stock_threshold": -1})", "low_stock_threshold");
    expect_field(parse_update_inventory_input, R"({"low_stock_threshold": 1.5})", "low_stock_threshold");
    expect_field(parse_update_inventory_input, R"({"low_stock_threshold": "10"})", "low_stock_threshold");
    expect_field(parse_adjust_inventory_input, R"({})", "delta");
    expect_field(parse_adjust_inventory_input, R"({"delta": 1.5})", "delta");
    expect_field(parse_adjust_inventory_input, R"({"delta": "5"})", "delta");
    expect_field(parse_adjust_inventory_input, R"({"delta": 5, "reason": 4})", "reason");
}

TEST(InventoryPayloadTest, ParsesAndValidatesInventoryListQuery) {
    const auto defaults = parse_inventory_list_query(drogon::HttpRequest::newHttpRequest());
    EXPECT_EQ(defaults.page, 1U);
    EXPECT_EQ(defaults.per_page, 20U);
    EXPECT_FALSE(defaults.product_id.has_value());
    EXPECT_FALSE(defaults.low_stock.has_value());
    EXPECT_EQ(defaults.sort_by, InventorySortField::updated_at);
    EXPECT_EQ(defaults.sort_order, InventorySortOrder::descending);

    const auto request = request_with_parameters({
        {"page", "2"},
        {"per_page", "50"},
        {"product_id", "7"},
        {"low_stock", "true"},
        {"sort_by", "quantity_available"},
        {"sort_order", "asc"},
    });
    const InventoryListQuery query = parse_inventory_list_query(request);
    EXPECT_EQ(query.page, 2U);
    EXPECT_EQ(query.per_page, 50U);
    ASSERT_TRUE(query.product_id.has_value());
    EXPECT_EQ(*query.product_id, 7U);
    ASSERT_TRUE(query.low_stock.has_value());
    EXPECT_TRUE(*query.low_stock);
    EXPECT_EQ(query.sort_by, InventorySortField::quantity_available);
    EXPECT_EQ(query.sort_order, InventorySortOrder::ascending);

    const InventoryListQuery false_filter = parse_inventory_list_query(request_with_parameters({{"low_stock", "0"}}));
    ASSERT_TRUE(false_filter.low_stock.has_value());
    EXPECT_FALSE(*false_filter.low_stock);

    const auto invalid = request_with_parameters({
        {"page", "0"},
        {"per_page", "101"},
        {"product_id", "0"},
        {"low_stock", "maybe"},
        {"sort_by", "quantity_reserved"},
        {"sort_order", "up"},
    });
    try {
        [[maybe_unused]] const auto ignored = parse_inventory_list_query(invalid);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 6U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "product_id");
        EXPECT_EQ(error.details()[3].field, "low_stock");
        EXPECT_EQ(error.details()[4].field, "sort_by");
        EXPECT_EQ(error.details()[5].field, "sort_order");
    }

    const auto adjustment_defaults = parse_inventory_adjustment_list_query(drogon::HttpRequest::newHttpRequest());
    EXPECT_EQ(adjustment_defaults.page, 1U);
    EXPECT_EQ(adjustment_defaults.per_page, 20U);

    const InventoryAdjustmentListQuery adjustment_query =
        parse_inventory_adjustment_list_query(request_with_parameters({{"page", "3"}, {"per_page", "10"}}));
    EXPECT_EQ(adjustment_query.page, 3U);
    EXPECT_EQ(adjustment_query.per_page, 10U);

    try {
        [[maybe_unused]] const auto ignored =
            parse_inventory_adjustment_list_query(request_with_parameters({{"page", "0"}, {"per_page", "101"}}));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 2U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
    }
}
