#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

#include <json/json.h>

#include "nexcart/application/cart/cart_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/cart_payload.h"

namespace {

using nexcart::application::cart::CartItemView;
using nexcart::application::cart::CartView;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::http::cart_to_json;
using nexcart::http::parse_add_cart_item;
using nexcart::http::parse_update_cart_item;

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

}

TEST(CartPayloadTest, SerializesCartWithItemsAndSubtotal) {
    CartItemView item;
    item.id = 4;
    item.product_id = 9;
    item.name = "Wireless Mouse";
    item.slug = "wireless-mouse";
    item.sku = "WM-001";
    item.price = "19.99";
    item.quantity = 2;
    item.line_total = "39.98";
    item.available_quantity = 10;
    item.is_available = true;
    item.created_at = "2026-01-01 00:00:00";
    item.updated_at = "2026-01-02 00:00:00";

    CartView cart;
    cart.id = 3;
    cart.user_id = 7;
    cart.items.push_back(item);
    cart.total_quantity = 2;
    cart.subtotal = "39.98";
    cart.created_at = "2026-01-01 00:00:00";
    cart.updated_at = "2026-01-02 00:00:00";

    const Json::Value json = cart_to_json(cart);
    EXPECT_EQ(json["id"].asUInt64(), 3U);
    EXPECT_EQ(json["user_id"].asUInt64(), 7U);
    EXPECT_EQ(json["total_quantity"].asUInt64(), 2U);
    EXPECT_EQ(json["subtotal"].asString(), "39.98");
    EXPECT_EQ(json["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["updated_at"].asString(), "2026-01-02 00:00:00");
    ASSERT_TRUE(json["items"].isArray());
    ASSERT_EQ(json["items"].size(), 1U);
    EXPECT_EQ(json["items"][0]["id"].asUInt64(), 4U);
    EXPECT_EQ(json["items"][0]["product_id"].asUInt64(), 9U);
    EXPECT_EQ(json["items"][0]["name"].asString(), "Wireless Mouse");
    EXPECT_EQ(json["items"][0]["slug"].asString(), "wireless-mouse");
    EXPECT_EQ(json["items"][0]["sku"].asString(), "WM-001");
    EXPECT_EQ(json["items"][0]["price"].asString(), "19.99");
    EXPECT_EQ(json["items"][0]["quantity"].asUInt(), 2U);
    EXPECT_EQ(json["items"][0]["line_total"].asString(), "39.98");
    EXPECT_EQ(json["items"][0]["available_quantity"].asUInt(), 10U);
    EXPECT_TRUE(json["items"][0]["is_available"].asBool());
}

TEST(CartPayloadTest, ParsesAddAndUpdatePayloadsWithDefaults) {
    const auto defaults = parse_add_cart_item(parse_json(R"({"product_id": 5})"));
    EXPECT_EQ(defaults.product_id, 5U);
    EXPECT_EQ(defaults.quantity, 1U);

    const auto explicit_values = parse_add_cart_item(parse_json(R"({"product_id": 6, "quantity": 3})"));
    EXPECT_EQ(explicit_values.product_id, 6U);
    EXPECT_EQ(explicit_values.quantity, 3U);

    const auto null_quantity = parse_add_cart_item(parse_json(R"({"product_id": 6, "quantity": null})"));
    EXPECT_EQ(null_quantity.quantity, 1U);

    const auto update = parse_update_cart_item(parse_json(R"({"quantity": 4})"));
    EXPECT_EQ(update.quantity, 4U);
}

TEST(CartPayloadTest, RejectsInvalidAddAndUpdatePayloads) {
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

    expect_field(parse_add_cart_item, R"({})", "product_id");
    expect_field(parse_add_cart_item, R"({"product_id": 0})", "product_id");
    expect_field(parse_add_cart_item, R"({"product_id": -1})", "product_id");
    expect_field(parse_add_cart_item, R"({"product_id": "5"})", "product_id");
    expect_field(parse_add_cart_item, R"({"product_id": 1, "quantity": 0})", "quantity");
    expect_field(parse_add_cart_item, R"({"product_id": 1, "quantity": -2})", "quantity");
    expect_field(parse_add_cart_item, R"({"product_id": 1, "quantity": 1.5})", "quantity");
    expect_field(parse_add_cart_item, R"({"product_id": 1, "quantity": "2"})", "quantity");
    expect_field(parse_add_cart_item, R"({"product_id": 1, "quantity": 4294967296})", "quantity");
    expect_field(parse_update_cart_item, R"({})", "quantity");
    expect_field(parse_update_cart_item, R"({"quantity": 0})", "quantity");
    expect_field(parse_update_cart_item, R"({"quantity": false})", "quantity");
}
