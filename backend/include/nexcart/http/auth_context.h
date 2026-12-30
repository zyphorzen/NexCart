#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <drogon/HttpRequest.h>

namespace nexcart::http {

struct AuthenticatedIdentity {
    std::uint64_t user_id{0};
    std::string role;
};

void set_authenticated_identity(const drogon::HttpRequestPtr& request, const AuthenticatedIdentity& identity);
[[nodiscard]] std::optional<AuthenticatedIdentity> authenticated_identity(const drogon::HttpRequestPtr& request);

}
