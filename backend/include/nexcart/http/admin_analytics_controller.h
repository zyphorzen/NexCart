#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/analytics/analytics_service.h"

namespace nexcart::http {

class AdminAnalyticsController : public drogon::HttpController<AdminAnalyticsController, false> {
public:
    explicit AdminAnalyticsController(std::shared_ptr<application::analytics::AnalyticsService> analytics_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminAnalyticsController::get_report, "/api/v1/admin/analytics", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void get_report(const drogon::HttpRequestPtr& request,
                    std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::analytics::AnalyticsService> analytics_service_;
};

}
