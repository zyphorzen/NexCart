#include "nexcart/domain/authorization/permission_policy.h"

#include <array>
#include <cstddef>

namespace nexcart::domain::authorization {
namespace {

constexpr std::array customer_permissions{
    Permission::access_customer_area, Permission::manage_own_profile, Permission::manage_own_addresses,
    Permission::manage_own_cart,      Permission::place_orders,       Permission::view_own_orders,
};

constexpr std::array admin_permissions{
    Permission::access_admin_area, Permission::manage_users,     Permission::manage_categories,
    Permission::manage_products,   Permission::manage_inventory, Permission::manage_orders,
    Permission::manage_payments,   Permission::view_analytics,
};

template <std::size_t Size>
bool contains(const std::array<Permission, Size>& permissions, Permission permission) noexcept {
    for (const Permission granted : permissions) {
        if (granted == permission) {
            return true;
        }
    }
    return false;
}

}

bool role_has_permission(Role role, Permission permission) noexcept {
    if (role == Role::admin) {
        return contains(admin_permissions, permission);
    }
    return contains(customer_permissions, permission);
}

std::vector<Permission> permissions_for(Role role) {
    if (role == Role::admin) {
        return {admin_permissions.begin(), admin_permissions.end()};
    }
    return {customer_permissions.begin(), customer_permissions.end()};
}

}
