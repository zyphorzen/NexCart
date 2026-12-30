#pragma once

#include <optional>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/application/categories/category_service.h"
#include "nexcart/domain/categories/category.h"
#include "nexcart/domain/categories/category_query.h"

namespace nexcart::http {

[[nodiscard]] Json::Value category_to_json(const domain::categories::Category& category);
[[nodiscard]] application::categories::CreateCategoryInput parse_create_category(const Json::Value& body);
[[nodiscard]] application::categories::UpdateCategoryInput parse_update_category(const Json::Value& body);
[[nodiscard]] domain::categories::CategoryListQuery parse_category_list_query(const drogon::HttpRequestPtr& request,
                                                                              bool include_active_filter);

}
