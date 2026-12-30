#include "nexcart/core/error.h"

#include <utility>

namespace nexcart::core {

std::string_view to_string(ErrorCode code) noexcept {
    switch (code) {
    case ErrorCode::bad_request:
        return "bad_request";
    case ErrorCode::validation_failed:
        return "validation_failed";
    case ErrorCode::unauthorized:
        return "unauthorized";
    case ErrorCode::forbidden:
        return "forbidden";
    case ErrorCode::not_found:
        return "not_found";
    case ErrorCode::method_not_allowed:
        return "method_not_allowed";
    case ErrorCode::conflict:
        return "conflict";
    case ErrorCode::rate_limited:
        return "rate_limited";
    case ErrorCode::internal_error:
        return "internal_error";
    case ErrorCode::service_unavailable:
        return "service_unavailable";
    }
    return "internal_error";
}

std::string_view default_message(ErrorCode code) noexcept {
    switch (code) {
    case ErrorCode::bad_request:
        return "The request could not be understood.";
    case ErrorCode::validation_failed:
        return "The request contains invalid data.";
    case ErrorCode::unauthorized:
        return "Authentication is required.";
    case ErrorCode::forbidden:
        return "You do not have permission to perform this action.";
    case ErrorCode::not_found:
        return "The requested resource was not found.";
    case ErrorCode::method_not_allowed:
        return "The request method is not allowed for this resource.";
    case ErrorCode::conflict:
        return "The request conflicts with the current state of the resource.";
    case ErrorCode::rate_limited:
        return "Too many requests. Please try again later.";
    case ErrorCode::internal_error:
        return "An unexpected error occurred.";
    case ErrorCode::service_unavailable:
        return "The service is temporarily unavailable.";
    }
    return "An unexpected error occurred.";
}

AppError::AppError(ErrorCode code) : AppError(code, std::string{default_message(code)}) {}

AppError::AppError(ErrorCode code, std::vector<ErrorDetail> details)
    : AppError(code, std::string{default_message(code)}, std::move(details)) {}

AppError::AppError(ErrorCode code, std::string message, std::vector<ErrorDetail> details)
    : std::runtime_error(std::move(message)), code_(code), details_(std::move(details)) {}

ErrorCode AppError::code() const noexcept {
    return code_;
}

const std::vector<ErrorDetail>& AppError::details() const noexcept {
    return details_;
}

}
