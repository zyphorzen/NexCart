#include "nexcart/http/admin_analytics_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/analytics/analytics_service.h"
#include "nexcart/core/error.h"
#include "nexcart/http/analytics_payload.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/auth_context.h"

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

AdminAnalyticsController::AdminAnalyticsController(
    std::shared_ptr<application::analytics::AnalyticsService> analytics_service)
    : analytics_service_(std::move(analytics_service)) {}

void AdminAnalyticsController::get_report(const drogon::HttpRequestPtr& request,
                                          std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto identity = require_identity(request);
    const auto report = analytics_service_->get_report(identity.role);
    callback(success_response(analytics_report_to_json(report)));
}

}
