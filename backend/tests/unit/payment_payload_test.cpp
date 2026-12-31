#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpRequest.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/domain/payments/payment.h"
#include "nexcart/domain/payments/payment_query.h"
#include "nexcart/http/payment_payload.h"

namespace {

using nexcart::application::payments::CreatePaymentInput;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::payments::Payment;
using nexcart::domain::payments::PaymentListQuery;
using nexcart::domain::payments::PaymentSortField;
using nexcart::domain::payments::PaymentSortOrder;
using nexcart::domain::payments::PaymentStatus;
using nexcart::http::parse_create_payment_input;
using nexcart::http::parse_payment_list_query;
using nexcart::http::payment_to_json;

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

TEST(PaymentPayloadTest, SerializesPaymentWithOptionalFields) {
    Payment payment;
    payment.id = 12;
    payment.order_id = 5;
    payment.user_id = 7;
    payment.provider = "mock";
    payment.provider_reference = "mock_key-1";
    payment.idempotency_key = "key-1";
    payment.status = PaymentStatus::paid;
    payment.amount = "40.00";
    payment.currency = "USD";
    payment.paid_at = "2026-01-02 00:00:00";
    payment.created_at = "2026-01-01 00:00:00";
    payment.updated_at = "2026-01-02 00:00:00";

    Json::Value json = payment_to_json(payment);
    EXPECT_EQ(json["id"].asUInt64(), 12U);
    EXPECT_EQ(json["order_id"].asUInt64(), 5U);
    EXPECT_EQ(json["user_id"].asUInt64(), 7U);
    EXPECT_EQ(json["provider"].asString(), "mock");
    EXPECT_EQ(json["provider_reference"].asString(), "mock_key-1");
    EXPECT_EQ(json["idempotency_key"].asString(), "key-1");
    EXPECT_EQ(json["status"].asString(), "paid");
    EXPECT_EQ(json["amount"].asString(), "40.00");
    EXPECT_EQ(json["currency"].asString(), "USD");
    EXPECT_TRUE(json["failure_reason"].isNull());
    EXPECT_EQ(json["paid_at"].asString(), "2026-01-02 00:00:00");
    EXPECT_EQ(json["created_at"].asString(), "2026-01-01 00:00:00");
    EXPECT_EQ(json["updated_at"].asString(), "2026-01-02 00:00:00");

    payment.status = PaymentStatus::failed;
    payment.failure_reason = "Mock payment declined.";
    payment.paid_at = std::nullopt;
    json = payment_to_json(payment);
    EXPECT_EQ(json["status"].asString(), "failed");
    EXPECT_EQ(json["failure_reason"].asString(), "Mock payment declined.");
    EXPECT_TRUE(json["paid_at"].isNull());
}

TEST(PaymentPayloadTest, ParsesCreatePaymentPayload) {
    const CreatePaymentInput defaults =
        parse_create_payment_input(parse_json(R"({"order_id": 8, "idempotency_key": "key-1"})"));
    EXPECT_EQ(defaults.order_id, 8U);
    EXPECT_EQ(defaults.idempotency_key, "key-1");
    EXPECT_FALSE(defaults.provider.has_value());

    const CreatePaymentInput explicit_provider =
        parse_create_payment_input(parse_json(R"({"order_id": 8, "idempotency_key": "key-2", "provider": "mock"})"));
    ASSERT_TRUE(explicit_provider.provider.has_value());
    EXPECT_EQ(*explicit_provider.provider, "mock");

    const CreatePaymentInput null_provider =
        parse_create_payment_input(parse_json(R"({"order_id": 8, "idempotency_key": "key-3", "provider": null})"));
    EXPECT_FALSE(null_provider.provider.has_value());

    const auto expect_field = [](const char* body, const char* field) {
        try {
            [[maybe_unused]] const auto ignored = parse_create_payment_input(parse_json(body));
            FAIL() << "expected validation failure for " << body;
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::validation_failed);
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, field);
        }
    };
    expect_field(R"({"idempotency_key": "key-1"})", "order_id");
    expect_field(R"({"order_id": 0, "idempotency_key": "key-1"})", "order_id");
    expect_field(R"({"order_id": -1, "idempotency_key": "key-1"})", "order_id");
    expect_field(R"({"order_id": "8", "idempotency_key": "key-1"})", "order_id");
    expect_field(R"({"order_id": 1.5, "idempotency_key": "key-1"})", "order_id");
    expect_field(R"({"order_id": 8})", "idempotency_key");
    expect_field(R"({"order_id": 8, "idempotency_key": 5})", "idempotency_key");
    expect_field(R"({"order_id": 8, "idempotency_key": "key-1", "provider": 2})", "provider");
}

TEST(PaymentPayloadTest, ParsesAndValidatesPaymentListQuery) {
    const PaymentListQuery defaults = parse_payment_list_query(drogon::HttpRequest::newHttpRequest(), true);
    EXPECT_EQ(defaults.page, 1U);
    EXPECT_EQ(defaults.per_page, 20U);
    EXPECT_FALSE(defaults.status.has_value());
    EXPECT_FALSE(defaults.order_id.has_value());
    EXPECT_FALSE(defaults.user_id.has_value());
    EXPECT_FALSE(defaults.provider.has_value());
    EXPECT_EQ(defaults.sort_by, PaymentSortField::created_at);
    EXPECT_EQ(defaults.sort_order, PaymentSortOrder::descending);

    const auto filtered = parse_payment_list_query(request_with_parameters({{"page", "2"},
                                                                            {"per_page", "50"},
                                                                            {"status", "failed"},
                                                                            {"order_id", "9"},
                                                                            {"user_id", "4"},
                                                                            {"provider", "mock"},
                                                                            {"sort_by", "amount"},
                                                                            {"sort_order", "asc"}}),
                                                   true);
    EXPECT_EQ(filtered.page, 2U);
    EXPECT_EQ(filtered.per_page, 50U);
    EXPECT_EQ(filtered.status, PaymentStatus::failed);
    EXPECT_EQ(filtered.order_id, 9U);
    EXPECT_EQ(filtered.user_id, 4U);
    ASSERT_TRUE(filtered.provider.has_value());
    EXPECT_EQ(*filtered.provider, "mock");
    EXPECT_EQ(filtered.sort_by, PaymentSortField::amount);
    EXPECT_EQ(filtered.sort_order, PaymentSortOrder::ascending);

    const auto customer_filtered = parse_payment_list_query(request_with_parameters({{"user_id", "0"}}), false);
    EXPECT_FALSE(customer_filtered.user_id.has_value());

    const auto expect_details = [](const std::vector<std::pair<std::string, std::string>>& parameters,
                                   bool allow_user_filter, const char* field) {
        try {
            [[maybe_unused]] const auto ignored =
                parse_payment_list_query(request_with_parameters(parameters), allow_user_filter);
            FAIL() << "expected validation failure for " << field;
        } catch (const AppError& error) {
            EXPECT_EQ(error.code(), ErrorCode::validation_failed);
            ASSERT_EQ(error.details().size(), 1U);
            EXPECT_EQ(error.details()[0].field, field);
        }
    };
    expect_details({{"page", "0"}}, true, "page");
    expect_details({{"per_page", "101"}}, true, "per_page");
    expect_details({{"status", "unknown"}}, true, "status");
    expect_details({{"order_id", "0"}}, true, "order_id");
    expect_details({{"user_id", "0"}}, true, "user_id");
    expect_details({{"provider", "   "}}, true, "provider");
    expect_details({{"sort_by", "status"}}, true, "sort_by");
    expect_details({{"sort_order", "up"}}, true, "sort_order");
}
