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
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"
#include "nexcart/http/product_payload.h"

namespace {

using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::products::Product;
using nexcart::domain::products::ProductImage;
using nexcart::domain::products::ProductListQuery;
using nexcart::domain::products::ProductSortField;
using nexcart::domain::products::ProductSortOrder;
using nexcart::http::parse_create_product;
using nexcart::http::parse_product_list_query;
using nexcart::http::parse_update_product;
using nexcart::http::product_to_json;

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

TEST(ProductPayloadTest, SerializesProductWithImagesAndNullableFields) {
    ProductImage image;
    image.id = 11;
    image.product_id = 7;
    image.url = "https://cdn.example.com/mouse.jpg";
    image.sort_order = 2;
    image.created_at = "2026-01-01 00:00:00";
    image.updated_at = "2026-01-02 00:00:00";

    Product product;
    product.id = 7;
    product.category_id = 3;
    product.name = "Wireless Mouse";
    product.slug = "wireless-mouse";
    product.sku = "WM-001";
    product.price = "19.99";
    product.is_active = false;
    product.images.push_back(image);
    product.created_at = "2026-01-01 00:00:00";
    product.updated_at = "2026-01-02 00:00:00";

    const Json::Value json = product_to_json(product);
    EXPECT_EQ(json["id"].asUInt64(), 7U);
    EXPECT_EQ(json["category_id"].asUInt64(), 3U);
    EXPECT_EQ(json["name"].asString(), "Wireless Mouse");
    EXPECT_EQ(json["slug"].asString(), "wireless-mouse");
    EXPECT_EQ(json["sku"].asString(), "WM-001");
    EXPECT_TRUE(json["description"].isNull());
    EXPECT_EQ(json["price"].asString(), "19.99");
    EXPECT_FALSE(json["is_active"].asBool());
    EXPECT_EQ(json["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["updated_at"].asString(), "2026-01-02 00:00:00");
    ASSERT_TRUE(json["images"].isArray());
    ASSERT_EQ(json["images"].size(), 1U);
    EXPECT_EQ(json["images"][0]["id"].asUInt64(), 11U);
    EXPECT_EQ(json["images"][0]["url"].asString(), "https://cdn.example.com/mouse.jpg");
    EXPECT_TRUE(json["images"][0]["alt_text"].isNull());
    EXPECT_EQ(json["images"][0]["sort_order"].asUInt(), 2U);
}

TEST(ProductPayloadTest, ParsesCreateProductWithDefaultsAndImages) {
    const auto defaults = parse_create_product(parse_json(R"({
        "category_id": 3,
        "name": "Wireless Mouse",
        "sku": "wm-001",
        "price": "19.5"
    })"));
    EXPECT_EQ(defaults.category_id, 3U);
    EXPECT_EQ(defaults.name, "Wireless Mouse");
    EXPECT_FALSE(defaults.slug.has_value());
    EXPECT_EQ(defaults.sku, "wm-001");
    EXPECT_FALSE(defaults.description.has_value());
    EXPECT_EQ(defaults.price, "19.5");
    EXPECT_TRUE(defaults.is_active);
    EXPECT_TRUE(defaults.images.empty());

    const auto explicit_values = parse_create_product(parse_json(R"({
        "category_id": 4,
        "name": "Wireless Mouse",
        "slug": "wireless-mouse",
        "sku": "WM-001",
        "description": "Ergonomic",
        "price": 19.99,
        "is_active": false,
        "images": [
            {"url": "https://cdn.example.com/front.jpg", "alt_text": "Front view", "sort_order": 2},
            {"url": "https://cdn.example.com/side.jpg", "alt_text": null}
        ]
    })"));
    EXPECT_EQ(explicit_values.category_id, 4U);
    ASSERT_TRUE(explicit_values.slug.has_value());
    EXPECT_EQ(*explicit_values.slug, "wireless-mouse");
    ASSERT_TRUE(explicit_values.description.has_value());
    EXPECT_EQ(*explicit_values.description, "Ergonomic");
    EXPECT_EQ(explicit_values.price, "19.99");
    EXPECT_FALSE(explicit_values.is_active);
    ASSERT_EQ(explicit_values.images.size(), 2U);
    EXPECT_EQ(explicit_values.images[0].url, "https://cdn.example.com/front.jpg");
    ASSERT_TRUE(explicit_values.images[0].alt_text.has_value());
    EXPECT_EQ(*explicit_values.images[0].alt_text, "Front view");
    ASSERT_TRUE(explicit_values.images[0].sort_order.has_value());
    EXPECT_EQ(*explicit_values.images[0].sort_order, 2U);
    EXPECT_FALSE(explicit_values.images[1].alt_text.has_value());
    EXPECT_FALSE(explicit_values.images[1].sort_order.has_value());

    const auto numeric_integer_price = parse_create_product(parse_json(R"({
        "category_id": 1,
        "name": "Book",
        "sku": "BK-1",
        "price": 100
    })"));
    EXPECT_EQ(numeric_integer_price.price, "100");
}

TEST(ProductPayloadTest, RejectsInvalidCreateProductPayloads) {
    const auto expect_validation_field = [](const char* body, const char* field) {
        try {
            [[maybe_unused]] const auto ignored = parse_create_product(parse_json(body));
            FAIL() << "expected validation failure for " << field;
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::validation_failed);
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, field);
        }
    };

    expect_validation_field(R"({"category_id":0,"name":"Mouse","sku":"WM-1","price":"10"})", "category_id");
    expect_validation_field(R"({"category_id":1,"name":5,"sku":"WM-1","price":"10"})", "name");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":5,"price":"10"})", "sku");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":-1})", "price");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":19.999})", "price");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":10000000000})", "price");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":"10","is_active":"yes"})",
                            "is_active");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":"10","images":{}})", "images");
    expect_validation_field(R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":"10","images":[{}]})",
                            "images[0].url");
    expect_validation_field(
        R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":"10","images":[{"url":"x","alt_text":5}]})",
        "images[0].alt_text");
    expect_validation_field(
        R"({"category_id":1,"name":"Mouse","sku":"WM-1","price":"10","images":[{"url":"x","sort_order":10001}]})",
        "images[0].sort_order");
}

TEST(ProductPayloadTest, ParsesPartialUpdateProductWithNullableFields) {
    const auto input = parse_update_product(parse_json(R"({
        "category_id": 2,
        "name": " Updated Mouse ",
        "sku": "wm-002",
        "description": null,
        "price": "25.5",
        "is_active": true,
        "images": []
    })"));
    ASSERT_TRUE(input.category_id.has_value());
    EXPECT_EQ(*input.category_id, 2U);
    ASSERT_TRUE(input.name.has_value());
    EXPECT_EQ(*input.name, " Updated Mouse ");
    ASSERT_TRUE(input.sku.has_value());
    EXPECT_EQ(*input.sku, "wm-002");
    ASSERT_TRUE(input.description.has_value());
    EXPECT_FALSE(input.description->has_value());
    ASSERT_TRUE(input.price.has_value());
    EXPECT_EQ(*input.price, "25.5");
    ASSERT_TRUE(input.is_active.has_value());
    EXPECT_TRUE(*input.is_active);
    ASSERT_TRUE(input.images.has_value());
    EXPECT_TRUE(input.images->empty());

    const auto description_update = parse_update_product(parse_json(R"({"description":" New description "})"));
    ASSERT_TRUE(description_update.description.has_value());
    ASSERT_TRUE(description_update.description->has_value());
    EXPECT_EQ(**description_update.description, " New description ");
    EXPECT_FALSE(description_update.name.has_value());

    try {
        [[maybe_unused]] const auto ignored = parse_update_product(parse_json(R"({"slug":null})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "slug");
    }

    try {
        [[maybe_unused]] const auto ignored = parse_update_product(parse_json(R"({"price":true})"));
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 1U);
        EXPECT_EQ(error.details()[0].field, "price");
    }
}

TEST(ProductPayloadTest, ParsesAndValidatesProductListQuery) {
    const auto defaults = parse_product_list_query(drogon::HttpRequest::newHttpRequest(), false);
    EXPECT_EQ(defaults.page, 1U);
    EXPECT_EQ(defaults.per_page, 20U);
    EXPECT_FALSE(defaults.search.has_value());
    EXPECT_FALSE(defaults.category_id.has_value());
    EXPECT_FALSE(defaults.is_active.has_value());
    EXPECT_FALSE(defaults.min_price.has_value());
    EXPECT_FALSE(defaults.max_price.has_value());
    EXPECT_EQ(defaults.sort_by, ProductSortField::created_at);
    EXPECT_EQ(defaults.sort_order, ProductSortOrder::descending);

    const auto request = request_with_parameters({
        {"page", "2"},
        {"per_page", "50"},
        {"search", "mouse"},
        {"category_id", "3"},
        {"min_price", "10.00"},
        {"max_price", "50.00"},
        {"is_active", "false"},
        {"sort_by", "price"},
        {"sort_order", "asc"},
    });
    const auto query = parse_product_list_query(request, true);
    EXPECT_EQ(query.page, 2U);
    EXPECT_EQ(query.per_page, 50U);
    ASSERT_TRUE(query.search.has_value());
    EXPECT_EQ(*query.search, "mouse");
    ASSERT_TRUE(query.category_id.has_value());
    EXPECT_EQ(*query.category_id, 3U);
    ASSERT_TRUE(query.min_price.has_value());
    EXPECT_EQ(*query.min_price, "10.00");
    ASSERT_TRUE(query.max_price.has_value());
    EXPECT_EQ(*query.max_price, "50.00");
    ASSERT_TRUE(query.is_active.has_value());
    EXPECT_FALSE(*query.is_active);
    EXPECT_EQ(query.sort_by, ProductSortField::price);
    EXPECT_EQ(query.sort_order, ProductSortOrder::ascending);

    const auto public_query = parse_product_list_query(request_with_parameters({{"is_active", "invalid"}}), false);
    EXPECT_FALSE(public_query.is_active.has_value());

    const auto invalid = request_with_parameters({
        {"page", "0"},
        {"per_page", "101"},
        {"category_id", "0"},
        {"is_active", "maybe"},
        {"sort_by", "sku"},
        {"sort_order", "up"},
    });
    try {
        [[maybe_unused]] const auto ignored = parse_product_list_query(invalid, true);
        FAIL() << "expected validation failure";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::validation_failed);
        ASSERT_EQ(error.details().size(), 6U);
        EXPECT_EQ(error.details()[0].field, "page");
        EXPECT_EQ(error.details()[1].field, "per_page");
        EXPECT_EQ(error.details()[2].field, "category_id");
        EXPECT_EQ(error.details()[3].field, "is_active");
        EXPECT_EQ(error.details()[4].field, "sort_by");
        EXPECT_EQ(error.details()[5].field, "sort_order");
    }
}
