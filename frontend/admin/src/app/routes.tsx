import type { RouteObject } from "react-router-dom";

import { adminSections } from "../admin/sections";
import { ProtectedRoute } from "../components/auth/ProtectedRoute";
import { RequirePermission } from "../components/auth/RequirePermission";
import { AdminLayout } from "../components/layout/AdminLayout";
import { AnalyticsPage } from "../pages/AnalyticsPage";
import { CategoriesPage } from "../pages/CategoriesPage";
import { CustomerDetailPage } from "../pages/CustomerDetailPage";
import { CustomersPage } from "../pages/CustomersPage";
import { DashboardPage } from "../pages/DashboardPage";
import { InventoryDetailPage } from "../pages/InventoryDetailPage";
import { InventoryPage } from "../pages/InventoryPage";
import { LoginPage } from "../pages/LoginPage";
import { ModulePlaceholderPage } from "../pages/ModulePlaceholderPage";
import { NotFoundPage } from "../pages/NotFoundPage";
import { OrderDetailPage } from "../pages/OrderDetailPage";
import { OrdersPage } from "../pages/OrdersPage";
import { ProductFormPage } from "../pages/ProductFormPage";
import { ProductsPage } from "../pages/ProductsPage";

const placeholderRoutes: RouteObject[] = adminSections
  .filter((section) => section.available !== true)
  .map((section) => ({
    path: section.path.replace(/^\//u, ""),
    element: (
      <RequirePermission permission={section.permission}>
        <ModulePlaceholderPage
          title={section.label}
          description={section.description}
          phase={section.phase}
        />
      </RequirePermission>
    ),
  }));

export const appRoutes: RouteObject[] = [
  {
    path: "/login",
    element: <LoginPage />,
  },
  {
    element: <ProtectedRoute />,
    children: [
      {
        element: <AdminLayout />,
        children: [
          {
            index: true,
            element: <DashboardPage />,
          },
          {
            path: "products",
            element: (
              <RequirePermission permission="manage_products">
                <ProductsPage />
              </RequirePermission>
            ),
          },
          {
            path: "products/new",
            element: (
              <RequirePermission permission="manage_products">
                <ProductFormPage />
              </RequirePermission>
            ),
          },
          {
            path: "products/categories",
            element: (
              <RequirePermission permission="manage_categories">
                <CategoriesPage />
              </RequirePermission>
            ),
          },
          {
            path: "products/:id/edit",
            element: (
              <RequirePermission permission="manage_products">
                <ProductFormPage />
              </RequirePermission>
            ),
          },
          {
            path: "inventory",
            element: (
              <RequirePermission permission="manage_inventory">
                <InventoryPage />
              </RequirePermission>
            ),
          },
          {
            path: "inventory/:productId",
            element: (
              <RequirePermission permission="manage_inventory">
                <InventoryDetailPage />
              </RequirePermission>
            ),
          },
          {
            path: "orders",
            element: (
              <RequirePermission permission="manage_orders">
                <OrdersPage />
              </RequirePermission>
            ),
          },
          {
            path: "orders/:id",
            element: (
              <RequirePermission permission="manage_orders">
                <OrderDetailPage />
              </RequirePermission>
            ),
          },
          {
            path: "customers",
            element: (
              <RequirePermission permission="manage_users">
                <CustomersPage />
              </RequirePermission>
            ),
          },
          {
            path: "customers/:id",
            element: (
              <RequirePermission permission="manage_users">
                <CustomerDetailPage />
              </RequirePermission>
            ),
          },
          {
            path: "analytics",
            element: (
              <RequirePermission permission="view_analytics">
                <AnalyticsPage />
              </RequirePermission>
            ),
          },
          ...placeholderRoutes,
          {
            path: "*",
            element: <NotFoundPage />,
          },
        ],
      },
    ],
  },
];
