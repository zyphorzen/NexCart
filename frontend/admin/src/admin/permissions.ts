import type { AdminAccess, AdminPermission } from "../api/types";

const permissionLabels: Record<AdminPermission, string> = {
  access_admin_area: "Access admin area",
  manage_users: "Manage customers",
  manage_categories: "Manage categories",
  manage_products: "Manage products",
  manage_inventory: "Manage inventory",
  manage_orders: "Manage orders",
  manage_payments: "Manage payments",
  view_analytics: "View analytics",
};

export function formatPermissionLabel(permission: string): string {
  return permissionLabels[permission as AdminPermission] ?? permission;
}

export function hasPermission(access: AdminAccess | null, permission: AdminPermission): boolean {
  return access !== null && access.permissions.includes(permission);
}
