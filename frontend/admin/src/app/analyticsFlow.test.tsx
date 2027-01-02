import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { AdminAccess, AnalyticsReport, AuthSession, User } from "../api/types";
import { AuthProvider } from "../auth/AuthProvider";
import { authSessionStore } from "../auth/sessionStore";
import { AppRoutes } from "./AppRoutes";

const timestamp = "2026-01-01T00:00:00Z";

const admin: User = {
  id: 1,
  email: "admin@nexcart.test",
  full_name: "Sari Admin",
  phone: null,
  role: "admin",
  is_active: true,
  email_verified_at: null,
  created_at: timestamp,
  updated_at: timestamp,
};

const adminSession: AuthSession = {
  token_type: "Bearer",
  access_token: "admin-access-1",
  refresh_token: "admin-refresh-1",
  expires_in: 900,
  user: admin,
};

const fullAccess: AdminAccess = {
  role: "admin",
  permissions: [
    "access_admin_area",
    "manage_users",
    "manage_categories",
    "manage_products",
    "manage_inventory",
    "manage_orders",
    "manage_payments",
    "view_analytics",
  ],
};

const report: AnalyticsReport = {
  sales_overview: {
    total_orders: 12,
    total_items_sold: 25,
    total_customers: 8,
    gross_sales: "1234.56",
    average_order_value: "102.88",
  },
  revenue: {
    paid_payment_count: 6,
    paid_revenue: "900.00",
    pending_revenue: "120.00",
    refunded_amount: "40.00",
  },
  order_statistics: [
    { status: "pending", order_count: 3, total_amount: "120.00" },
    { status: "delivered", order_count: 5, total_amount: "900.00" },
  ],
  payment_statistics: [
    { status: "paid", payment_count: 6, total_amount: "900.00" },
    { status: "pending", payment_count: 2, total_amount: "120.00" },
    { status: "failed", payment_count: 1, total_amount: "45.00" },
  ],
  product_performance: [
    {
      product_id: 7,
      product_name: "Aurora Headphones",
      product_sku: "AUR-001",
      units_sold: 4,
      revenue: "519.96",
    },
  ],
  inventory_statistics: {
    total_products: 10,
    active_products: 8,
    total_on_hand: 100,
    total_reserved: 11,
    total_available: 89,
    low_stock_products: 2,
    out_of_stock_products: 1,
    inventory_value: "450.50",
  },
};

function mockResponse(status: number, body?: unknown): Response {
  return {
    ok: status >= 200 && status < 300,
    status,
    text: () => Promise.resolve(body === undefined ? "" : JSON.stringify(body)),
  } as Response;
}

function successResponse(data: unknown): Response {
  return mockResponse(200, { success: true, data });
}

function errorResponse(status: number, code: string, message: string): Response {
  return mockResponse(status, { success: false, error: { code, message } });
}

function requestPath(input: RequestInfo | URL): string {
  const value =
    typeof input === "string" ? input : input instanceof URL ? input.toString() : input.url;
  return new URL(value, "http://localhost").pathname;
}

function renderApp(initialPath: string) {
  return render(
    <AuthProvider>
      <MemoryRouter initialEntries={[initialPath]}>
        <AppRoutes />
      </MemoryRouter>
    </AuthProvider>,
  );
}

function installBaseHandlers(
  fetchMock: ReturnType<typeof vi.fn<typeof fetch>>,
  access: AdminAccess = fullAccess,
) {
  fetchMock.mockImplementation((input, init) => {
    const path = requestPath(input);
    const method = init?.method ?? "GET";
    if (path === "/api/v1/auth/me" && method === "GET") {
      return Promise.resolve(successResponse(admin));
    }
    if (path === "/api/v1/admin/access" && method === "GET") {
      return Promise.resolve(successResponse(access));
    }
    throw new Error(`Unexpected request: ${method} ${path}`);
  });
}

describe("admin analytics dashboard", () => {
  beforeEach(() => {
    authSessionStore.setSession(adminSession);
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("renders analytics sections and requests the report with authentication", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/analytics" && method === "GET") {
        return Promise.resolve(successResponse(report));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/analytics");

    expect(await screen.findByRole("heading", { name: "Analytics" })).toBeInTheDocument();
    const sales = (await screen.findByRole("heading", { name: "Sales overview" })).closest("section");
    expect(sales).not.toBeNull();
    if (sales !== null) {
      expect(within(sales).getByText("$1,234.56")).toBeInTheDocument();
      expect(within(sales).getByText("$102.88")).toBeInTheDocument();
      expect(within(sales).getByText("12")).toBeInTheDocument();
      expect(within(sales).getByText("25")).toBeInTheDocument();
      expect(within(sales).getByText("8")).toBeInTheDocument();
    }
    expect(screen.getByRole("heading", { name: "Revenue statistics" })).toBeInTheDocument();
    const paymentTable = screen.getByRole("table", { name: "Payment statistics by status" });
    const paidRow = within(paymentTable).getByText("Paid").closest("tr");
    expect(paidRow).not.toBeNull();
    if (paidRow !== null) {
      expect(within(paidRow).getByText("6")).toBeInTheDocument();
      expect(within(paidRow).getByText("$900.00")).toBeInTheDocument();
    }
    expect(within(paymentTable).getByText("Failed")).toBeInTheDocument();
    const orderTable = screen.getByRole("table", { name: "Order statistics by status" });
    const deliveredRow = within(orderTable).getByText("Delivered").closest("tr");
    expect(deliveredRow).not.toBeNull();
    if (deliveredRow !== null) {
      expect(within(deliveredRow).getByText("5")).toBeInTheDocument();
      expect(within(deliveredRow).getByText("$900.00")).toBeInTheDocument();
    }
    const inventory = screen
      .getByRole("heading", { name: "Inventory statistics" })
      .closest("section");
    expect(inventory).not.toBeNull();
    if (inventory !== null) {
      expect(within(inventory).getByText("Total products")).toBeInTheDocument();
      expect(within(inventory).getByText("10")).toBeInTheDocument();
      expect(within(inventory).getByText("$450.50")).toBeInTheDocument();
      expect(within(inventory).getByText("Low stock products")).toBeInTheDocument();
      expect(within(inventory).getByText("Out of stock products")).toBeInTheDocument();
    }
    const productTable = screen.getByRole("table", { name: "Top product performance" });
    const productLink = within(productTable).getByRole("link", { name: "Aurora Headphones" });
    expect(productLink).toHaveAttribute("href", "/products/7/edit");
    expect(within(productTable).getByText("SKU: AUR-001")).toBeInTheDocument();
    expect(within(productTable).getByText("$519.96")).toBeInTheDocument();

    const analyticsCalls = fetchMock.mock.calls.filter(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/analytics" &&
        (init?.method ?? "GET") === "GET",
    );
    expect(analyticsCalls).toHaveLength(1);
    const headers = analyticsCalls[0]?.[1]?.headers as Record<string, string> | undefined;
    expect(headers?.Authorization).toBe("Bearer admin-access-1");
  });

  it("recovers from errors and reloads analytics on refresh", async () => {
    let attempts = 0;
    const updatedReport: AnalyticsReport = {
      ...report,
      sales_overview: { ...report.sales_overview, gross_sales: "2000.00" },
      product_performance: [],
    };
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/analytics" && method === "GET") {
        attempts += 1;
        if (attempts === 1) {
          return Promise.resolve(
            errorResponse(503, "service_unavailable", "Analytics are temporarily unavailable."),
          );
        }
        return Promise.resolve(successResponse(attempts === 2 ? report : updatedReport));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/analytics");

    expect(
      await screen.findByText("Analytics are temporarily unavailable."),
    ).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Try again" }));
    expect(await screen.findByText("$1,234.56")).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Refresh" }));
    expect(await screen.findByText("$2,000.00")).toBeInTheDocument();
    expect(screen.getByText("No product sales yet")).toBeInTheDocument();
    expect(attempts).toBe(3);
    await waitFor(() => {
      expect(screen.getByRole("button", { name: "Refresh" })).toBeEnabled();
    });
  });

  it("keeps product performance read-only without the products permission", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, {
      role: "admin",
      permissions: ["access_admin_area", "view_analytics"],
    });
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/analytics" && method === "GET") {
        return Promise.resolve(successResponse(report));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/analytics");

    expect(await screen.findByText("Aurora Headphones")).toBeInTheDocument();
    expect(
      screen.queryByRole("link", { name: "Aurora Headphones" }),
    ).not.toBeInTheDocument();
  });

  it("denies analytics without the analytics permission", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, {
      role: "admin",
      permissions: ["access_admin_area", "manage_orders"],
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/analytics");

    expect(await screen.findByRole("heading", { name: "Access denied" })).toBeInTheDocument();
    const analyticsCalls = fetchMock.mock.calls.filter(
      ([input]) => requestPath(input) === "/api/v1/admin/analytics",
    );
    expect(analyticsCalls).toHaveLength(0);
  });
});
