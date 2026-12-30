#pragma once

#include <optional>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/application/products/product_service.h"
#include "nexcart/domain/products/product.h"
#include "nexcart/domain/products/product_query.h"

namespace nexcart::http {

[[nodiscard]] Json::Value product_image_to_json(const domain::products::ProductImage& image);
[[nodiscard]] Json::Value product_to_json(const domain::products::Product& product);
[[nodiscard]] application::products::CreateProductInput parse_create_product(const Json::Value& body);
[[nodiscard]] application::products::UpdateProductInput parse_update_product(const Json::Value& body);
[[nodiscard]] domain::products::ProductListQuery parse_product_list_query(const drogon::HttpRequestPtr& request,
                                                                          bool include_active_filter);

}
