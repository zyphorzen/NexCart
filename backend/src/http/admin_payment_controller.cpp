#include "nexcart/http/admin_payment_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/payments/payment_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"
#include "nexcart/http/payload_helpers.h"
#include "nexcart/http/payment_payload.h"

namespace nexcart::http {
namespace {

AuthenticatedIdentity require_identity(const drogon::HttpRequestPtr& request) {
    const auto identity = authenticated_identity(request);
    if (!identity.has_value()) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    return *identity;
}

}

AdminPaymentController::AdminPaymentController(std::shared_ptr<application::payments::PaymentService> payment_service)
    : payment_service_(std::move(payment_service)) {}

void AdminPaymentController::list_payments(const drogon::HttpRequestPtr& request,
                                           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto query = parse_payment_list_query(request, true);
    const auto result = payment_service_->list_all_payments(identity.role, query);
    Json::Value data{Json::arrayValue};
    for (const auto& payment : result.payments) {
        data.append(payment_to_json(payment));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void AdminPaymentController::get_payment(const drogon::HttpRequestPtr& request,
                                         std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto payment_id = parse_path_id(request, "id");
    const auto payment = payment_service_->get_any_payment(identity.role, payment_id);
    callback(success_response(payment_to_json(payment)));
}

void AdminPaymentController::verify_payment(const drogon::HttpRequestPtr& request,
                                            std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto payment_id = parse_path_id(request, "id");
    const auto payment = payment_service_->verify_any_payment(identity.role, payment_id);
    callback(success_response(payment_to_json(payment)));
}

}
