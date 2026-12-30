#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/http/category_payload.h"

namespace {

using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::categories::Category;
using nexcart::domain::categories::CategorySortField;
using nexcart::domain::categories::CategorySortOrder;
using nexcart::http::category_to_json;
using nexcart::http::parse_category_list_query;
using nexcart::http::parse_create_category;
using nexcart::http::parse_update_category;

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

TEST(CategoryPayloadTest, SerializesCategoryWithNullableFields) {
    Category category;
    category.id = 7;
    category.parent_id = 3;
    category.name = "Laptops";
    category.slug = "laptops";
    category.description = "Portable computers";
    category.is_active = false;
    category.created_at = "2026-01-01 00:00:00";
    category.updated_at = "2026-01-02 00:00:00";

    const Json::Value json = category_to_json(category);
    EXPECT_EQ(json["id"].asUInt64(), 7U);
    EXPECT_EQ(json["parent_id"].asUInt64(), 3U);
    EXPECT_EQ(json["name"].asString(), "Laptops");
    EXPECT_EQ(json["slug"].asString(), "laptops");
    EXPECT_EQ(json["description"].asString(), "Portable computers");
    EXPECT_FALSE(json["is_active"].asBool());
    EXPECT_EQ(json["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["updated_at"].asString(), "2026-01-02 00:00:00");

    Category root;
    root.id = 1;
    root.name = "Root";
    root.slug = "root";
    const Json::Value root_json = category_to_json(root);
    EXPECT_TRUE(root_json["parent_id"].isNull());
    EXPECT_TRUE(root_json["description"].isNull());
    EXPECT_TRUE(root_json["is_active"].asBool());
}

TEST(CategoryPayloadTest, ParsesCreateCategoryWithDefaultsAndExplicitValues) {
    const auto defaults = parse_create_category(parse_json(R"({"name":" Electronics "})"));
    EXPECT_EQ(defaults.name, " Electronics ");
    EXPECT_FALSE(defaults.slug.has_value());
    EXPECT_FALSE(defaults.description.has_value());
    EXPECT_FALSE(defaults.parent_id.has_value());
    EXPECT_TRUE(defaults.is_active);

    const auto explicit_values = parse_create_category(
        parse_json(R"({"name":"Laptops","slug":"laptops","description":"Portable","parent_id":4,"is_active":false})"));
    EXPECT_EQ(explicit_values.name, "Laptops");
    ASSERT_TRUE(explicit_values.slug.has_value());
    EXPECT_EQ(*explicit_values.slug, "laptops");
    ASSERT_TRUE(explicit_values.description.has_value());
    EXPECT_EQ(*explicit_values.description, "Portable");
    ASSERT_TRUE(explicit_values.parent_id.has_value());
    EXPECT_EQ(*explicit_values.parent_id, 4U);
    EXPECT_FALSE(explicit_values.is_active);

    const auto explicit_nulls = parse_create_category(
        parse_json(R"({"name":"Laptops","slug":null,"description":null,"parent_id":null,"is_active":null})"));
    EXPECT_FALSE(explicit_nulls.slug.has_value());
    EXPECT_FALSE(explicit_nulls.description.has_value());
    EXPECT_FALSE(explicit_nulls.parent_id.has_value());
    EXPECT_TRUE(explicit_nulls.is_active);
}

TEST(CategoryPayloadTest, RejectsInvalidCreateCategoryPayloads) {
    try {
        [[maybe_unused]] const auto ignored = parse_create_category(parse_json(R"({"name":5})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "name");
    }

    try {
        [[maybe_unused]] const auto ignored = parse_create_category(parse_json(R"({"name":"Laptops","parent_id":0})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "parent_id");
    }

    try {
        [[maybe_unused]] const auto ignored =
            parse_create_category(parse_json(R"({"name":"Laptops","is_active":"yes"})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "is_active");
    }
}

TEST(CategoryPayloadTest, ParsesPartialUpdateCategoryWithNullableFields) {
    const auto input = parse_update_category(
        parse_json(R"({"description":null,"parent_id":null,"is_active":true,"name":" Laptops "})"));
    ASSERT_TRUE(input.name.has_value());
    EXPECT_EQ(*input.name, " Laptops ");
    EXPECT_FALSE(input.slug.has_value());
    ASSERT_TRUE(input.description.has_value());
    EXPECT_FALSE(input.description->has_value());
    ASSERT_TRUE(input.parent_id.has_value());
    EXPECT_FALSE(input.parent_id->has_value());
    ASSERT_TRUE(input.is_active.has_value());
    EXPECT_TRUE(*input.is_active);

    const auto parent_update = parse_update_category(parse_json(R"({"parent_id":9})"));
    ASSERT_TRUE(parent_update.parent_id.has_value());
    ASSERT_TRUE(parent_update.parent_id->has_value());
    EXPECT_EQ(**parent_update.parent_id, 9U);

    try {
        [[maybe_unused]] const auto ignored = parse_update_category(parse_json(R"({"slug":null})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "slug");
    }

    try {
        [[maybe_unused]] const auto ignored = parse_update_category(parse_json(R"({"parent_id":-1})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "parent_id");
    }
}

TEST(CategoryPayloadTest, ParsesAndValidatesCategoryListQuery) {
    const auto defaults = parse_category_list_query(drogon::HttpRequest::newHttpRequest(), false);
    EXPECT_EQ(defaults.page, 1U);
    EXPECT_EQ(defaults.per_page, 20U);
    EXPECT_FALSE(defaults.search.has_value());
    EXPECT_FALSE(defaults.parent_id.has_value());
    EXPECT_FALSE(defaults.is_active.has_value());
    EXPECT_EQ(defaults.sort_by, CategorySortField::name);
    EXPECT_EQ(defaults.sort_order, CategorySortOrder::ascending);

    const auto request = request_with_parameters({
        {"page", "2"},
        {"per_page", "50"},
        {"search", "laptop"},
        {"parent_id", "3"},
        {"is_active", "false"},
        {"sort_by", "created_at"},
        {"sort_order", "desc"},
    });
    const auto query = parse_category_list_query(request, true);
    EXPECT_EQ(query.page, 2U);
    EXPECT_EQ(query.per_page, 50U);
    ASSERT_TRUE(query.search.has_value());
    EXPECT_EQ(*query.search, "laptop");
    ASSERT_TRUE(query.parent_id.has_value());
    EXPECT_EQ(*query.parent_id, 3U);
    ASSERT_TRUE(query.is_active.has_value());
    EXPECT_FALSE(*query.is_active);
    EXPECT_EQ(query.sort_by, CategorySortField::created_at);
    EXPECT_EQ(query.sort_order, CategorySortOrder::descending);

    const auto public_query = parse_category_list_query(request_with_parameters({{"is_active", "invalid"}}), false);
    EXPECT_FALSE(public_query.is_active.has_value());

    const auto invalid = request_with_parameters({
        {"page", "0"},
        {"per_page", "101"},
        {"parent_id", "0"},
        {"is_active", "maybe"},
        {"sort_by", "slug"},
        {"sort_order", "up"},
    });
    try {
        [[maybe_unused]] const auto ignored = parse_category_list_query(invalid, true);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 6U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "parent_id");
        EXPECT_EQ(error.details()[3].field, "is_active");
        EXPECT_EQ(error.details()[4].field, "sort_by");
        EXPECT_EQ(error.details()[5].field, "sort_order");
    }
}
