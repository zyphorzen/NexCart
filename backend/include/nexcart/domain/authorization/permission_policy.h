#pragma once

#include <vector>

#include "nexcart/domain/authorization/permission.h"
#include "nexcart/domain/authorization/role.h"

namespace nexcart::domain::authorization {

[[nodiscard]] bool role_has_permission(Role role, Permission permission) noexcept;
[[nodiscard]] std::vector<Permission> permissions_for(Role role);

}
