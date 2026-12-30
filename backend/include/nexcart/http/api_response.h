#pragma once

#include <string_view>
#include <vector>

#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <json/json.h>

#include "nexcart/core/error.h"

namespace nexcart::http {

[[nodiscard]] drogon::HttpStatusCode http_status_for(core::ErrorCode code) noexcept;
[[nodiscard]] core::ErrorCode error_code_for_status(drogon::HttpStatusCode status) noexcept;

[[nodiscard]] drogon::HttpResponsePtr success_response(const Json::Value& data,
                                                       drogon::HttpStatusCode status = drogon::k200OK);
[[nodiscard]] drogon::HttpResponsePtr success_response(const Json::Value& data, const Json::Value& meta,
                                                       drogon::HttpStatusCode status = drogon::k200OK);

[[nodiscard]] drogon::HttpResponsePtr error_response(const core::AppError& error);
[[nodiscard]] drogon::HttpResponsePtr error_response(core::ErrorCode code, std::string_view message = {},
                                                     std::vector<core::ErrorDetail> details = {});
[[nodiscard]] drogon::HttpResponsePtr framework_error_response(drogon::HttpStatusCode status);
[[nodiscard]] drogon::HttpResponsePtr no_content_response();

}
