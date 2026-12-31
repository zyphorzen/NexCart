#pragma once

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/application/orders/order_service.h"
#include "nexcart/domain/orders/order.h"
#include "nexcart/domain/orders/order_query.h"

namespace nexcart::http {

[[nodiscard]] Json::Value order_to_json(const domain::orders::Order& order);
[[nodiscard]] application::orders::CheckoutInput parse_checkout_input(const Json::Value& body);
[[nodiscard]] application::orders::UpdateOrderStatusInput parse_update_order_status_input(const Json::Value& body);
[[nodiscard]] domain::orders::OrderListQuery parse_order_list_query(const drogon::HttpRequestPtr& request,
                                                                    bool allow_user_filter);

}
