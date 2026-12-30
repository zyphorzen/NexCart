#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/core/error.h"

namespace {

using nexcart::application::authorization::AuthorizationService;
using nexcart::core::AppError;
using nexcart::core::ErrorCode;
using nexcart::domain::authorization::Permission;
using nexcart::domain::authorization::Role;

}

TEST(AuthorizationServiceTest, EvaluatesRolePermissions) {
    const AuthorizationService service;

    EXPECT_TRUE(service.is_allowed("customer", Permission::access_customer_area));
    EXPECT_TRUE(service.is_allowed("customer", Permission::place_orders));
    EXPECT_FALSE(service.is_allowed("customer", Permission::access_admin_area));
    EXPECT_FALSE(service.is_allowed("customer", Permission::manage_users));

    EXPECT_TRUE(service.is_allowed("admin", Permission::access_admin_area));
    EXPECT_TRUE(service.is_allowed("admin", Permission::manage_users));
    EXPECT_FALSE(service.is_allowed("admin", Permission::access_customer_area));
    EXPECT_FALSE(service.is_allowed("admin", Permission::place_orders));

    EXPECT_FALSE(service.is_allowed("unknown", Permission::access_customer_area));
    EXPECT_FALSE(service.is_allowed("", Permission::access_admin_area));
}

TEST(AuthorizationServiceTest, RequiresPermissionsAndRejectsInsufficientRoles) {
    const AuthorizationService service;

    EXPECT_NO_THROW(service.require_permission("admin", Permission::manage_products));
    EXPECT_NO_THROW(service.require_permission("customer", Permission::manage_own_cart));

    try {
        service.require_permission("customer", Permission::manage_products);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
        EXPECT_EQ(std::string{error.what()}, "You do not have permission to perform this action.");
    }

    try {
        service.require_role("admin", Role::customer);
        FAIL() << "expected forbidden";
    } catch (const AppError& error) {
        EXPECT_EQ(error.code(), ErrorCode::forbidden);
    }

    EXPECT_NO_THROW(service.require_role("customer", Role::customer));
    EXPECT_NO_THROW(service.require_role("admin", Role::admin));
}

TEST(AuthorizationServiceTest, ListsPermissionNamesForKnownRoles) {
    const AuthorizationService service;

    const auto admin_permissions = service.permission_names("admin");
    ASSERT_EQ(admin_permissions.size(), 8U);
    EXPECT_EQ(admin_permissions[0], "access_admin_area");
    EXPECT_EQ(admin_permissions[1], "manage_users");
    EXPECT_EQ(admin_permissions[7], "view_analytics");

    const auto customer_permissions = service.permission_names("customer");
    ASSERT_EQ(customer_permissions.size(), 6U);
    EXPECT_EQ(customer_permissions[0], "access_customer_area");
    EXPECT_EQ(customer_permissions[5], "view_own_orders");

    EXPECT_TRUE(service.permission_names("unknown").empty());
}
