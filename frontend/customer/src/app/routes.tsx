import type { RouteObject } from "react-router-dom";

import { AccountLayout } from "../components/account/AccountLayout";
import { ProtectedRoute } from "../components/auth/ProtectedRoute";
import { CustomerLayout } from "../components/layout/CustomerLayout";
import { AccountPage } from "../pages/AccountPage";
import { AddressesPage } from "../pages/AddressesPage";
import { CartPage } from "../pages/CartPage";
import { CheckoutPage } from "../pages/CheckoutPage";
import { HomePage } from "../pages/HomePage";
import { LoginPage } from "../pages/LoginPage";
import { NotFoundPage } from "../pages/NotFoundPage";
import { OrderConfirmationPage } from "../pages/OrderConfirmationPage";
import { OrderDetailPage } from "../pages/OrderDetailPage";
import { OrdersPage } from "../pages/OrdersPage";
import { ProductDetailPage } from "../pages/ProductDetailPage";
import { ProductListPage } from "../pages/ProductListPage";
import { RegisterPage } from "../pages/RegisterPage";

export const appRoutes: RouteObject[] = [
  {
    path: "/",
    element: <CustomerLayout />,
    children: [
      {
        index: true,
        element: <HomePage />,
      },
      {
        path: "products",
        element: <ProductListPage />,
      },
      {
        path: "products/:id",
        element: <ProductDetailPage />,
      },
      {
        path: "login",
        element: <LoginPage />,
      },
      {
        path: "register",
        element: <RegisterPage />,
      },
      {
        element: <ProtectedRoute />,
        children: [
          {
            path: "account",
            element: <AccountLayout />,
            children: [
              {
                index: true,
                element: <AccountPage />,
              },
              {
                path: "addresses",
                element: <AddressesPage />,
              },
              {
                path: "orders",
                element: <OrdersPage />,
              },
              {
                path: "orders/:id",
                element: <OrderDetailPage />,
              },
            ],
          },
          {
            path: "cart",
            element: <CartPage />,
          },
          {
            path: "checkout",
            element: <CheckoutPage />,
          },
          {
            path: "orders/:id/confirmation",
            element: <OrderConfirmationPage />,
          },
        ],
      },
      {
        path: "*",
        element: <NotFoundPage />,
      },
    ],
  },
];
