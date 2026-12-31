#include "nexcart/http/cart_payload.h"

#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <json/json.h>

#include "nexcart/application/cart/cart_service.h"
#include "nexcart/core/error.h"

namespace nexcart::http {
namespace {

std::uint64_t parse_positive_id_value(const Json::Value& value) {
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw > 0U) {
            return static_cast<std::uint64_t>(raw);
        }
    } else if (value.isInt64()) {
        const auto raw = value.asInt64();
        if (raw > 0) {
            return static_cast<std::uint64_t>(raw);
        }
    }
    throw core::AppError(core::ErrorCode::validation_failed,
                         std::vector<core::ErrorDetail>{{"product_id", "must be a positive integer"}});
}

std::uint32_t parse_quantity_value(const Json::Value& value) {
    if (value.isUInt64()) {
        const auto raw = value.asUInt64();
        if (raw > 0U && raw <= static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max())) {
            return static_cast<std::uint32_t>(raw);
        }
    } else if (value.isInt64()) {
        const auto raw = value.asInt64();
        if (raw > 0 && static_cast<std::uint64_t>(raw) <= std::numeric_limits<std::uint32_t>::max()) {
            return static_cast<std::uint32_t>(raw);
        }
    }
    throw core::AppError(core::ErrorCode::validation_failed,
                         std::vector<core::ErrorDetail>{{"quantity", "must be a positive integer"}});
}

Json::Value cart_item_to_json(const application::cart::CartItemView& item) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(item.id);
    data["product_id"] = static_cast<Json::UInt64>(item.product_id);
    data["name"] = item.name;
    data["slug"] = item.slug;
    data["sku"] = item.sku;
    data["price"] = item.price;
    data["quantity"] = static_cast<Json::UInt>(item.quantity);
    data["line_total"] = item.line_total;
    data["available_quantity"] = static_cast<Json::UInt>(item.available_quantity);
    data["is_available"] = item.is_available;
    data["created_at"] = item.created_at;
    data["updated_at"] = item.updated_at;
    return data;
}

}

Json::Value cart_to_json(const application::cart::CartView& cart) {
    Json::Value data{Json::objectValue};
    data["id"] = static_cast<Json::UInt64>(cart.id);
    data["user_id"] = static_cast<Json::UInt64>(cart.user_id);
    Json::Value items{Json::arrayValue};
    for (const auto& item : cart.items) {
        items.append(cart_item_to_json(item));
    }
    data["items"] = std::move(items);
    data["total_quantity"] = static_cast<Json::UInt64>(cart.total_quantity);
    data["subtotal"] = cart.subtotal;
    data["created_at"] = cart.created_at;
    data["updated_at"] = cart.updated_at;
    return data;
}

application::cart::AddCartItemInput parse_add_cart_item(const Json::Value& body) {
    application::cart::AddCartItemInput input;
    input.product_id = parse_positive_id_value(body["product_id"]);
    if (body.isMember("quantity") && !body["quantity"].isNull()) {
        input.quantity = parse_quantity_value(body["quantity"]);
    }
    return input;
}

application::cart::UpdateCartItemInput parse_update_cart_item(const Json::Value& body) {
    application::cart::UpdateCartItemInput input;
    input.quantity = parse_quantity_value(body["quantity"]);
    return input;
}

}
