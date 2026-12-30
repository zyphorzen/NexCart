#pragma once

#include <string_view>

namespace nexcart::domain::authorization {

enum class Permission {
    access_customer_area,
    manage_own_profile,
    manage_own_addresses,
    manage_own_cart,
    place_orders,
    view_own_orders,
    access_admin_area,
    manage_users,
    manage_categories,
    manage_products,
    manage_inventory,
    manage_orders,
    manage_payments,
    view_analytics,
};

[[nodiscard]] std::string_view to_string(Permission permission) noexcept;

}
