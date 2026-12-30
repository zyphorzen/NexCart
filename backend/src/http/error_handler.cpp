#include "nexcart/http/error_handler.h"

#include <functional>

#include <drogon/drogon.h>

#include "nexcart/core/error.h"
#include "nexcart/http/api_response.h"

namespace nexcart::http {

drogon::HttpResponsePtr exception_response(const std::exception& error) {
    if (const auto* app_error = dynamic_cast<const core::AppError*>(&error); app_error != nullptr) {
        if (app_error->code() == core::ErrorCode::internal_error) {
            LOG_ERROR << "Application internal error: " << app_error->what();
            return error_response(core::ErrorCode::internal_error);
        }
        return error_response(*app_error);
    }

    LOG_ERROR << "Unhandled exception: " << error.what();
    return error_response(core::ErrorCode::internal_error);
}

void register_error_handlers(drogon::HttpAppFramework& app) {
    app.setCustomErrorHandler(
        [](drogon::HttpStatusCode status, const drogon::HttpRequestPtr&) { return framework_error_response(status); });

    app.setCustom404Page(framework_error_response(drogon::k404NotFound));

    app.setExceptionHandler(
        [](const std::exception& error, const drogon::HttpRequestPtr&,
           std::function<void(const drogon::HttpResponsePtr&)>&& callback) { callback(exception_response(error)); });
}

}
