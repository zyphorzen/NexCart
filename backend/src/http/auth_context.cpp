#include "nexcart/http/auth_context.h"

#include <cstdint>
#include <optional>
#include <string>

#include <drogon/Attribute.h>

namespace nexcart::http {
namespace {

constexpr const char* user_id_attribute = "nexcart.auth.user_id";
constexpr const char* role_attribute = "nexcart.auth.role";

}

void set_authenticated_identity(const drogon::HttpRequestPtr& request, const AuthenticatedIdentity& identity) {
    request->attributes()->insert(user_id_attribute, identity.user_id);
    request->attributes()->insert(role_attribute, identity.role);
}

std::optional<AuthenticatedIdentity> authenticated_identity(const drogon::HttpRequestPtr& request) {
    const auto& attributes = request->attributes();
    if (!attributes->find(user_id_attribute) || !attributes->find(role_attribute)) {
        return std::nullopt;
    }
    return AuthenticatedIdentity{attributes->get<std::uint64_t>(user_id_attribute),
                                 attributes->get<std::string>(role_attribute)};
}

}
