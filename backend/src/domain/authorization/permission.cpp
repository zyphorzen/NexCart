#include "nexcart/domain/authorization/permission.h"

#include <string_view>

namespace nexcart::domain::authorization {

std::string_view to_string(Permission permission) noexcept {
    switch (permission) {
    case Permission::access_customer_area:
        return "access_customer_area";
    case Permission::manage_own_profile:
        return "manage_own_profile";
    case Permission::manage_own_addresses:
        return "manage_own_addresses";
    case Permission::manage_own_cart:
        return "manage_own_cart";
    case Permission::place_orders:
        return "place_orders";
    case Permission::view_own_orders:
        return "view_own_orders";
    case Permission::access_admin_area:
        return "access_admin_area";
    case Permission::manage_users:
        return "manage_users";
    case Permission::manage_categories:
        return "manage_categories";
    case Permission::manage_products:
        return "manage_products";
    case Permission::manage_inventory:
        return "manage_inventory";
    case Permission::manage_orders:
        return "manage_orders";
    case Permission::manage_payments:
        return "manage_payments";
    case Permission::view_analytics:
        return "view_analytics";
    }
    return "";
}

}
