#pragma once

#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace nexcart::core {

enum class ErrorCode {
    bad_request,
    validation_failed,
    unauthorized,
    forbidden,
    not_found,
    method_not_allowed,
    conflict,
    rate_limited,
    internal_error,
    service_unavailable,
};

struct ErrorDetail {
    std::string field;
    std::string message;
};

[[nodiscard]] std::string_view to_string(ErrorCode code) noexcept;
[[nodiscard]] std::string_view default_message(ErrorCode code) noexcept;

class AppError : public std::runtime_error {
public:
    explicit AppError(ErrorCode code);
    AppError(ErrorCode code, std::vector<ErrorDetail> details);
    AppError(ErrorCode code, std::string message, std::vector<ErrorDetail> details = {});

    [[nodiscard]] ErrorCode code() const noexcept;
    [[nodiscard]] const std::vector<ErrorDetail>& details() const noexcept;

private:
    ErrorCode code_;
    std::vector<ErrorDetail> details_;
};

}
