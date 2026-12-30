#include "nexcart/http/health_controller.h"

#include <functional>
#include <string>
#include <utility>

#include <drogon/drogon.h>
#include <drogon/orm/DbClient.h>
#include <json/json.h>

#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"

namespace nexcart::http {

void HealthController::check(const drogon::HttpRequestPtr&,
                             std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto database = drogon::app().getDbClient();
    if (database == nullptr) {
        callback(error_response(core::ErrorCode::service_unavailable));
        return;
    }

    auto respond = std::move(callback);
    database->execSqlAsync(
        "SELECT 1",
        [respond](const drogon::orm::Result&) {
            Json::Value data{Json::objectValue};
            data["status"] = "ok";
            data["database"] = "up";
            respond(success_response(data));
        },
        [respond](const drogon::orm::DrogonDbException& error) {
            LOG_ERROR << "Database health check failed: " << error.base().what();
            respond(error_response(core::ErrorCode::service_unavailable));
        });
}

}
