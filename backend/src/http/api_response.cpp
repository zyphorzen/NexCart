#include "nexcart/http/api_response.h"

#include <string>
#include <utility>
#include <vector>

namespace nexcart::http {
namespace {

drogon::HttpResponsePtr make_json_response(drogon::HttpStatusCode status, Json::Value body) {
    auto response = drogon::HttpResponse::newHttpJsonResponse(std::move(body));
    response->setStatusCode(status);
    return response;
}

drogon::HttpResponsePtr build_success_response(const Json::Value& data, const Json::Value* meta,
                                               drogon::HttpStatusCode status) {
    Json::Value body{Json::objectValue};
    body["success"] = true;
    body["data"] = data;
    if (meta != nullptr) {
        body["meta"] = *meta;
    }
    return make_json_response(status, std::move(body));
}

Json::Value build_error_object(const core::AppError& error) {
    const bool is_internal_error = error.code() == core::ErrorCode::internal_error;
    Json::Value error_object{Json::objectValue};
    error_object["code"] = std::string{core::to_string(error.code())};
    error_object["message"] =
        is_internal_error ? std::string{core::default_message(error.code())} : std::string{error.what()};

    if (!is_internal_error && !error.details().empty()) {
        Json::Value details{Json::arrayValue};
        for (const auto& detail : error.details()) {
            Json::Value detail_object{Json::objectValue};
            detail_object["field"] = detail.field;
            detail_object["message"] = detail.message;
            details.append(std::move(detail_object));
        }
        error_object["details"] = std::move(details);
    }

    return error_object;
}

}

drogon::HttpStatusCode http_status_for(core::ErrorCode code) noexcept {
    switch (code) {
    case core::ErrorCode::bad_request:
        return drogon::k400BadRequest;
    case core::ErrorCode::validation_failed:
        return drogon::k422UnprocessableEntity;
    case core::ErrorCode::unauthorized:
        return drogon::k401Unauthorized;
    case core::ErrorCode::forbidden:
        return drogon::k403Forbidden;
    case core::ErrorCode::not_found:
        return drogon::k404NotFound;
    case core::ErrorCode::method_not_allowed:
        return drogon::k405MethodNotAllowed;
    case core::ErrorCode::conflict:
        return drogon::k409Conflict;
    case core::ErrorCode::rate_limited:
        return drogon::k429TooManyRequests;
    case core::ErrorCode::internal_error:
        return drogon::k500InternalServerError;
    case core::ErrorCode::service_unavailable:
        return drogon::k503ServiceUnavailable;
    }
    return drogon::k500InternalServerError;
}

core::ErrorCode error_code_for_status(drogon::HttpStatusCode status) noexcept {
    switch (status) {
    case drogon::k400BadRequest:
        return core::ErrorCode::bad_request;
    case drogon::k401Unauthorized:
        return core::ErrorCode::unauthorized;
    case drogon::k403Forbidden:
        return core::ErrorCode::forbidden;
    case drogon::k404NotFound:
        return core::ErrorCode::not_found;
    case drogon::k405MethodNotAllowed:
        return core::ErrorCode::method_not_allowed;
    case drogon::k409Conflict:
        return core::ErrorCode::conflict;
    case drogon::k422UnprocessableEntity:
        return core::ErrorCode::validation_failed;
    case drogon::k429TooManyRequests:
        return core::ErrorCode::rate_limited;
    case drogon::k503ServiceUnavailable:
        return core::ErrorCode::service_unavailable;
    case drogon::k500InternalServerError:
        return core::ErrorCode::internal_error;
    default:
        break;
    }

    if (static_cast<int>(status) >= 500) {
        return core::ErrorCode::internal_error;
    }
    return core::ErrorCode::bad_request;
}

drogon::HttpResponsePtr success_response(const Json::Value& data, drogon::HttpStatusCode status) {
    return build_success_response(data, nullptr, status);
}

drogon::HttpResponsePtr success_response(const Json::Value& data, const Json::Value& meta,
                                         drogon::HttpStatusCode status) {
    return build_success_response(data, &meta, status);
}

drogon::HttpResponsePtr error_response(const core::AppError& error) {
    Json::Value body{Json::objectValue};
    body["success"] = false;
    body["error"] = build_error_object(error);
    return make_json_response(http_status_for(error.code()), std::move(body));
}

drogon::HttpResponsePtr error_response(core::ErrorCode code, std::string_view message,
                                       std::vector<core::ErrorDetail> details) {
    const std::string resolved_message =
        message.empty() ? std::string{core::default_message(code)} : std::string{message};
    const core::AppError error{code, resolved_message, std::move(details)};
    return error_response(error);
}

drogon::HttpResponsePtr framework_error_response(drogon::HttpStatusCode status) {
    return error_response(error_code_for_status(status));
}

drogon::HttpResponsePtr no_content_response() {
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(drogon::k204NoContent);
    return response;
}

}
