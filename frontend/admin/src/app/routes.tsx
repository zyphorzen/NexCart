import type { RouteObject } from "react-router-dom";

import { adminSections } from "../admin/sections";
import { ProtectedRoute } from "../components/auth/ProtectedRoute";
import { RequirePermission } from "../components/auth/RequirePermission";
import { AdminLayout } from "../components/layout/AdminLayout";
import { DashboardPage } from "../pages/DashboardPage";
import { LoginPage } from "../pages/LoginPage";
import { ModulePlaceholderPage } from "../pages/ModulePlaceholderPage";
import { NotFoundPage } from "../pages/NotFoundPage";

const moduleRoutes: RouteObject[] = adminSections.map((section) => ({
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
          ...moduleRoutes,
          {
            path: "*",
            element: <NotFoundPage />,
          },
        ],
      },
    ],
  },
];
