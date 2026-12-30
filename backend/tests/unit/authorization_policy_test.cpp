#include <gtest/gtest.h>

#include <array>
#include <string_view>

#include "nexcart/domain/authorization/permission.h"
#include "nexcart/domain/authorization/permission_policy.h"
#include "nexcart/domain/authorization/role.h"

namespace {

using nexcart::domain::authorization::parse_role;
using nexcart::domain::authorization::Permission;
using nexcart::domain::authorization::permissions_for;
using nexcart::domain::authorization::Role;
using nexcart::domain::authorization::role_has_permission;
using nexcart::domain::authorization::to_string;

constexpr std::array all_permissions{
    Permission::access_customer_area, Permission::manage_own_profile, Permission::manage_own_addresses,
    Permission::manage_own_cart,      Permission::place_orders,       Permission::view_own_orders,
    Permission::access_admin_area,    Permission::manage_users,       Permission::manage_categories,
    Permission::manage_products,      Permission::manage_inventory,   Permission::manage_orders,
    Permission::manage_payments,      Permission::view_analytics,
};

}

TEST(AuthorizationPolicyTest, ParsesKnownRolesAndRejectsUnknownNames) {
    const auto customer = parse_role("customer");
    const auto admin = parse_role("admin");

    ASSERT_TRUE(customer.has_value());
    ASSERT_TRUE(admin.has_value());
    EXPECT_EQ(*customer, Role::customer);
    EXPECT_EQ(*admin, Role::admin);
    EXPECT_EQ(to_string(*customer), "customer");
    EXPECT_EQ(to_string(*admin), "admin");

    EXPECT_FALSE(parse_role("").has_value());
    EXPECT_FALSE(parse_role("Customer").has_value());
    EXPECT_FALSE(parse_role("superadmin").has_value());
    EXPECT_FALSE(parse_role("guest").has_value());
}

TEST(AuthorizationPolicyTest, CustomerRoleGrantsOnlyCustomerPermissions) {
    for (const Permission permission : all_permissions) {
        const bool expected =
            permission == Permission::access_customer_area || permission == Permission::manage_own_profile ||
            permission == Permission::manage_own_addresses || permission == Permission::manage_own_cart ||
            permission == Permission::place_orders || permission == Permission::view_own_orders;
        EXPECT_EQ(role_has_permission(Role::customer, permission), expected) << to_string(permission);
    }

    const auto permissions = permissions_for(Role::customer);
    ASSERT_EQ(permissions.size(), 6U);
    EXPECT_EQ(permissions[0], Permission::access_customer_area);
    EXPECT_EQ(permissions[5], Permission::view_own_orders);
}

TEST(AuthorizationPolicyTest, AdminRoleGrantsOnlyAdministrativePermissions) {
    for (const Permission permission : all_permissions) {
        const bool expected = permission == Permission::access_admin_area || permission == Permission::manage_users ||
                              permission == Permission::manage_categories ||
                              permission == Permission::manage_products || permission == Permission::manage_inventory ||
                              permission == Permission::manage_orders || permission == Permission::manage_payments ||
                              permission == Permission::view_analytics;
        EXPECT_EQ(role_has_permission(Role::admin, permission), expected) << to_string(permission);
    }

    const auto permissions = permissions_for(Role::admin);
    ASSERT_EQ(permissions.size(), 8U);
    EXPECT_EQ(permissions[0], Permission::access_admin_area);
    EXPECT_EQ(permissions[7], Permission::view_analytics);
}
