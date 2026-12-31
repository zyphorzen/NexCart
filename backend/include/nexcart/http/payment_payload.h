#pragma once

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/application/payments/payment_service.h"
#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_query.h"

namespace nexcart::http {

[[nodiscard]] Json::Value payment_to_json(const domain::payments::Payment& payment);
[[nodiscard]] application::payments::CreatePaymentInput parse_create_payment_input(const Json::Value& body);
[[nodiscard]] domain::payments::PaymentListQuery parse_payment_list_query(const drogon::HttpRequestPtr& request,
                                                                          bool allow_user_filter);

}
