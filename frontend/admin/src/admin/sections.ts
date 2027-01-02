import type { AdminPermission } from "../api/types";

export interface AdminSection {
  path: string;
  label: string;
  description: string;
  permission: AdminPermission;
  phase: string;
  available?: boolean;
}

export const adminSections: readonly AdminSection[] = [
  {
    path: "/products",
    label: "Products",
    description: "Create, edit, and organize catalog products, categories, and images.",
    permission: "manage_products",
    phase: "Phase 21",
    available: true,
  },
  {
    path: "/inventory",
    label: "Inventory",
    description: "Review stock levels, adjust quantities, and inspect stock history.",
    permission: "manage_inventory",
    phase: "Phase 22",
    available: true,
  },
  {
    path: "/orders",
    label: "Orders",
    description: "Process orders, update statuses, verify payments, and handle cancellations.",
    permission: "manage_orders",
    phase: "Phase 23",
    available: true,
  },
  {
    path: "/customers",
    label: "Customers",
    description: "Search customer accounts and review customer details.",
    permission: "manage_users",
    phase: "Phase 24",
    available: true,
  },
  {
    path: "/analytics",
    label: "Analytics",
    description: "Track sales, revenue, orders, products, and inventory performance.",
    permission: "view_analytics",
    phase: "Phase 25",
    available: true,
  },
];
