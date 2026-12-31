#pragma once

#include <json/json.h>

#include "nexcart/application/cart/cart_service.h"

namespace nexcart::http {

[[nodiscard]] Json::Value cart_to_json(const application::cart::CartView& cart);
[[nodiscard]] application::cart::AddCartItemInput parse_add_cart_item(const Json::Value& body);
[[nodiscard]] application::cart::UpdateCartItemInput parse_update_cart_item(const Json::Value& body);

}
