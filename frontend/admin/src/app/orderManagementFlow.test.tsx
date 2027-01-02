import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type {
  AdminAccess,
  AuthSession,
  Order,
  Pagination,
  Payment,
  User,
} from "../api/types";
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

const pendingOrder: Order = {
  id: 101,
  user_id: 7,
  status: "pending",
  subtotal: "259.98",
  total_amount: "259.98",
  shipping_address: {
    recipient_name: "Budi Buyer",
    phone: "+628123456789",
    address_line_1: "Jl. Sudirman No. 10",
    address_line_2: "Unit 5",
    city: "Jakarta",
    state: "DKI Jakarta",
    postal_code: "10220",
    country_code: "ID",
  },
  items: [
    {
      id: 1,
      product_id: 7,
      product_name: "Aurora Headphones",
      product_slug: "aurora-headphones",
      product_sku: "AUR-001",
      unit_price: "129.99",
      quantity: 2,
      line_total: "259.98",
      created_at: timestamp,
      updated_at: timestamp,
    },
  ],
  cancelled_at: null,
  created_at: timestamp,
  updated_at: timestamp,
};

const cancelledOrder: Order = {
  id: 102,
  user_id: 9,
  status: "cancelled",
  subtotal: "45.00",
  total_amount: "45.00",
  shipping_address: {
    recipient_name: "Dewi Buyer",
    phone: "+628129999999",
    address_line_1: "Jl. Merdeka No. 2",
    address_line_2: null,
    city: "Bandung",
    state: null,
    postal_code: "40111",
    country_code: "ID",
  },
  items: [
    {
      id: 2,
      product_id: 8,
      product_name: "Desk Lamp",
      product_slug: "desk-lamp",
      product_sku: "LMP-002",
      unit_price: "45.00",
      quantity: 1,
      line_total: "45.00",
      created_at: timestamp,
      updated_at: timestamp,
    },
  ],
  cancelled_at: "2026-01-01T02:00:00Z",
  created_at: timestamp,
  updated_at: "2026-01-01T02:00:00Z",
};

const pendingPayment: Payment = {
  id: 44,
  order_id: 101,
  user_id: 7,
  provider: "mock",
  provider_reference: "mock_pay-101",
  idempotency_key: "pay-101",
  status: "pending",
  amount: "259.98",
  currency: "USD",
  failure_reason: null,
  paid_at: null,
  created_at: timestamp,
  updated_at: timestamp,
};

function mockResponse(status: number, body?: unknown): Response {
  return {
    ok: status >= 200 && status < 300,
    status,
    text: () => Promise.resolve(body === undefined ? "" : JSON.stringify(body)),
  } as Response;
}

function successResponse(data: unknown, pagination?: Pagination): Response {
  return mockResponse(200, {
    success: true,
    data,
    ...(pagination === undefined ? {} : { meta: { pagination } }),
  });
}

function errorResponse(
  status: number,
  code: string,
  message: string,
  details?: unknown[],
): Response {
  return mockResponse(status, {
    success: false,
    error: {
      code,
      message,
      ...(details === undefined ? {} : { details }),
    },
  });
}

function requestUrl(input: RequestInfo | URL): string {
  if (typeof input === "string") {
    return input;
  }
  if (input instanceof URL) {
    return input.toString();
  }
  return input.url;
}

function requestPath(input: RequestInfo | URL): string {
  return new URL(requestUrl(input), "http://localhost").pathname;
}

function requestJson(init: RequestInit | undefined): Record<string, unknown> {
  if (typeof init?.body !== "string") {
    return {};
  }
  const parsed: unknown = JSON.parse(init.body);
  return typeof parsed === "object" && parsed !== null
    ? (parsed as Record<string, unknown>)
    : {};
}

function callsTo(
  fetchMock: ReturnType<typeof vi.fn<typeof fetch>>,
  path: string,
  method: string,
) {
  return fetchMock.mock.calls.filter(
    ([input, init]) => requestPath(input) === path && (init?.method ?? "GET") === method,
  );
}

function orderListRequests(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>) {
  return fetchMock.mock.calls
    .filter(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/orders" &&
        (init?.method ?? "GET") === "GET",
    )
    .map(([input]) => new URL(requestUrl(input), "http://localhost"));
}

function paymentListRequests(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>) {
  return fetchMock.mock.calls
    .filter(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/payments" &&
        (init?.method ?? "GET") === "GET",
    )
    .map(([input]) => new URL(requestUrl(input), "http://localhost"));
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

describe("admin order management", () => {
  beforeEach(() => {
    authSessionStore.setSession(adminSession);
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("lists orders with customer filters, sorting, pagination, and validation", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/orders" && method === "GET") {
        const url = new URL(requestUrl(input), "http://localhost");
        const page = Number(url.searchParams.get("page") ?? "1");
        if (url.searchParams.get("status") === "cancelled") {
          return Promise.resolve(
            successResponse([cancelledOrder], {
              page: 1,
              per_page: 10,
              total_items: 1,
              total_pages: 1,
            }),
          );
        }
        return Promise.resolve(
          successResponse([pendingOrder], {
            page,
            per_page: 10,
            total_items: 12,
            total_pages: 2,
          }),
        );
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp(
      "/orders?page=2&status=pending&user_id=7&sort_by=total_amount&sort_order=asc",
    );

    expect(await screen.findByText("Order #101")).toBeInTheDocument();
    expect(screen.getByText("Customer #7")).toBeInTheDocument();
    expect(screen.getByText("2 items")).toBeInTheDocument();
    expect(screen.getByText("$259.98")).toBeInTheDocument();
    expect(screen.getByText("12 orders")).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();
    const orderRow = screen.getByText("Order #101").closest("tr");
    expect(orderRow).not.toBeNull();
    if (orderRow !== null) {
      expect(within(orderRow).getByText("Pending")).toBeInTheDocument();
      expect(
        within(orderRow).getByRole("link", { name: "View order #101" }),
      ).toHaveAttribute("href", "/orders/101");
    }

    const initialRequest = orderListRequests(fetchMock)[0];
    expect(initialRequest?.searchParams.get("page")).toBe("2");
    expect(initialRequest?.searchParams.get("status")).toBe("pending");
    expect(initialRequest?.searchParams.get("user_id")).toBe("7");
    expect(initialRequest?.searchParams.get("sort_by")).toBe("total_amount");
    expect(initialRequest?.searchParams.get("sort_order")).toBe("asc");

    await user.click(screen.getByRole("button", { name: "Previous" }));
    await waitFor(() => {
      const last = orderListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });

    const requestCount = orderListRequests(fetchMock).length;
    const customerIdInput = screen.getByLabelText("Customer ID");
    await user.clear(customerIdInput);
    await user.type(customerIdInput, "abc");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));
    expect(screen.getByText("Enter a positive whole customer ID.")).toBeInTheDocument();
    expect(orderListRequests(fetchMock)).toHaveLength(requestCount);

    await user.clear(customerIdInput);
    await user.type(customerIdInput, "9");
    await user.selectOptions(screen.getByLabelText("Order status"), "cancelled");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));

    expect(await screen.findByText("Order #102")).toBeInTheDocument();
    await waitFor(() => {
      const last = orderListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("status")).toBe("cancelled");
      expect(last?.searchParams.get("user_id")).toBe("9");
      expect(last?.searchParams.get("page")).toBe("1");
      expect(last?.searchParams.get("sort_by")).toBe("total_amount");
      expect(last?.searchParams.get("sort_order")).toBe("asc");
    });
    const cancelledRow = screen.getByText("Order #102").closest("tr");
    expect(cancelledRow).not.toBeNull();
    if (cancelledRow !== null) {
      expect(within(cancelledRow).getByText("Cancelled")).toBeInTheDocument();
      expect(within(cancelledRow).getByText("Customer #9")).toBeInTheDocument();
      expect(within(cancelledRow).getByText("1 item")).toBeInTheDocument();
    }

    await user.selectOptions(screen.getByLabelText("Sort by"), "updated_at:desc");
    await waitFor(() => {
      const last = orderListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("sort_by")).toBe("updated_at");
      expect(last?.searchParams.get("sort_order")).toBe("desc");
      expect(last?.searchParams.get("status")).toBe("cancelled");
      expect(last?.searchParams.get("user_id")).toBe("9");
    });

    await user.click(screen.getByRole("button", { name: "Clear filters" }));
    await waitFor(() => {
      const last = orderListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("status")).toBeNull();
      expect(last?.searchParams.get("user_id")).toBeNull();
      expect(last?.searchParams.get("sort_by")).toBe("created_at");
      expect(last?.searchParams.get("sort_order")).toBe("desc");
      expect(last?.searchParams.get("page")).toBe("1");
    });
  });

  it("shows error and empty states for the order listing", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    let attempts = 0;
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/orders" && method === "GET") {
        attempts += 1;
        if (attempts === 1) {
          return Promise.resolve(
            errorResponse(503, "service_unavailable", "Orders are temporarily unavailable."),
          );
        }
        return Promise.resolve(
          successResponse([], {
            page: 1,
            per_page: 10,
            total_items: 0,
            total_pages: 0,
          }),
        );
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/orders");

    expect(
      await screen.findByText("Orders are temporarily unavailable."),
    ).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Try again" }));
    expect(await screen.findByText("No orders found")).toBeInTheDocument();
    expect(
      screen.getByText("Customer orders will appear here after checkout."),
    ).toBeInTheDocument();
    expect(attempts).toBe(2);
  });

  it("updates order status, handles cancellation conflicts, and verifies payments", async () => {
    let currentOrder = pendingOrder;
    let currentPayment = pendingPayment;
    let cancelAttempts = 0;
    let verifyAttempts = 0;
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      const url = new URL(requestUrl(input), "http://localhost");
      if (path === "/api/v1/admin/orders/101" && method === "GET") {
        return Promise.resolve(successResponse(currentOrder));
      }
      if (path === "/api/v1/admin/orders/101/status" && method === "PATCH") {
        const body = requestJson(init);
        if (body.status === "confirmed") {
          currentOrder = {
            ...currentOrder,
            status: "confirmed",
            updated_at: "2026-01-01T00:10:00Z",
          };
          return Promise.resolve(successResponse(currentOrder));
        }
        if (body.status === "cancelled") {
          cancelAttempts += 1;
          if (cancelAttempts === 1) {
            return Promise.resolve(
              errorResponse(409, "conflict", "Invalid order status transition."),
            );
          }
          currentOrder = {
            ...currentOrder,
            status: "cancelled",
            cancelled_at: "2026-01-01T00:30:00Z",
            updated_at: "2026-01-01T00:30:00Z",
          };
          return Promise.resolve(successResponse(currentOrder));
        }
        return Promise.resolve(errorResponse(422, "validation_failed", "Invalid status."));
      }
      if (path === "/api/v1/admin/payments" && method === "GET") {
        const page = Number(url.searchParams.get("page") ?? "1");
        return Promise.resolve(
          successResponse([currentPayment], {
            page,
            per_page: 10,
            total_items: 12,
            total_pages: 2,
          }),
        );
      }
      if (path === "/api/v1/admin/payments/44/verify" && method === "POST") {
        verifyAttempts += 1;
        if (verifyAttempts === 1) {
          return Promise.resolve(
            errorResponse(409, "conflict", "Payment cannot be verified."),
          );
        }
        currentPayment = {
          ...currentPayment,
          status: "paid",
          paid_at: "2026-01-01T01:00:00Z",
          updated_at: "2026-01-01T01:00:00Z",
        };
        return Promise.resolve(successResponse(currentPayment));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/orders/101?page=2");

    expect(
      await screen.findByRole("heading", { name: "Order details" }),
    ).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Order #101" })).toBeInTheDocument();
    expect(screen.getByText("Customer #7")).toBeInTheDocument();
    expect(screen.getByText("2 items")).toBeInTheDocument();
    expect(screen.getByText("Aurora Headphones")).toBeInTheDocument();
    expect(screen.getByText("SKU: AUR-001")).toBeInTheDocument();
    expect(screen.getByText("Budi Buyer")).toBeInTheDocument();
    expect(screen.getByText("Jl. Sudirman No. 10")).toBeInTheDocument();
    expect(screen.getByText("Unit 5")).toBeInTheDocument();
    expect(screen.getByText("Jakarta, DKI Jakarta, 10220")).toBeInTheDocument();

    const summaryHeading = screen.getByRole("heading", { name: "Order #101" });
    const summary = summaryHeading.closest("section");
    expect(summary).not.toBeNull();
    if (summary !== null) {
      expect(within(summary).getByText("Pending")).toBeInTheDocument();
    }

    expect(await screen.findByText("Payment #44")).toBeInTheDocument();
    expect(screen.getByText("mock · mock_pay-101")).toBeInTheDocument();
    expect(screen.getByText("12 payments")).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Verify payment #44" })).toBeInTheDocument();

    const paymentRequests = paymentListRequests(fetchMock);
    expect(paymentRequests[0]?.searchParams.get("order_id")).toBe("101");
    expect(paymentRequests[0]?.searchParams.get("page")).toBe("2");
    expect(paymentRequests[0]?.searchParams.get("per_page")).toBe("10");
    expect(paymentRequests[0]?.searchParams.get("sort_by")).toBe("created_at");
    expect(paymentRequests[0]?.searchParams.get("sort_order")).toBe("desc");
    const paymentListCall = fetchMock.mock.calls.find(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/payments" &&
        (init?.method ?? "GET") === "GET",
    );
    const paymentListHeaders = paymentListCall?.[1]?.headers as
      | Record<string, string>
      | undefined;
    expect(paymentListHeaders?.Authorization).toBe("Bearer admin-access-1");

    const paymentNavigation = screen.getByRole("navigation", {
      name: "Payment pagination",
    });
    await user.click(within(paymentNavigation).getByRole("button", { name: "Previous" }));
    await waitFor(() => {
      const last = paymentListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });
    expect(await screen.findByText("Page 1 of 2")).toBeInTheDocument();
    expect(await screen.findByText("Payment #44")).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Confirm order" }));
    expect(await screen.findByText("Order status updated to Confirmed.")).toBeInTheDocument();
    expect(
      await screen.findByRole("button", { name: "Start processing" }),
    ).toBeInTheDocument();
    expect(screen.queryByRole("button", { name: "Confirm order" })).not.toBeInTheDocument();
    const confirmedSummary = screen
      .getByRole("heading", { name: "Order #101" })
      .closest("section");
    expect(confirmedSummary).not.toBeNull();
    if (confirmedSummary !== null) {
      expect(within(confirmedSummary).getByText("Confirmed")).toBeInTheDocument();
    }

    await user.click(screen.getByRole("button", { name: "Cancel order" }));
    expect(
      screen.getByText("Confirm cancellation of order #101?"),
    ).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Confirm cancellation" })).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Keep order" }));
    expect(
      screen.queryByText("Confirm cancellation of order #101?"),
    ).not.toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Cancel order" }));
    await user.click(screen.getByRole("button", { name: "Confirm cancellation" }));
    expect(
      await screen.findByText("Invalid order status transition."),
    ).toBeInTheDocument();
    expect(screen.getByText("Confirm cancellation of order #101?")).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Start processing" })).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Confirm cancellation" }));
    expect(
      await screen.findByText("Order cancelled. Reserved stock has been released."),
    ).toBeInTheDocument();
    expect(await screen.findByText("This order is in a final state and cannot be changed.")).toBeInTheDocument();
    expect(screen.queryByRole("button", { name: "Cancel order" })).not.toBeInTheDocument();
    expect(screen.queryByRole("button", { name: "Start processing" })).not.toBeInTheDocument();
    const cancelledSummary = screen
      .getByRole("heading", { name: "Order #101" })
      .closest("section");
    expect(cancelledSummary).not.toBeNull();
    if (cancelledSummary !== null) {
      expect(within(cancelledSummary).getByText("Cancelled")).toBeInTheDocument();
      expect(
        within(cancelledSummary).getByText(/This order was cancelled/u),
      ).toBeInTheDocument();
    }

    const statusCalls = callsTo(fetchMock, "/api/v1/admin/orders/101/status", "PATCH");
    expect(statusCalls).toHaveLength(3);
    expect(requestJson(statusCalls[0]?.[1])).toEqual({ status: "confirmed" });
    expect(requestJson(statusCalls[1]?.[1])).toEqual({ status: "cancelled" });
    expect(requestJson(statusCalls[2]?.[1])).toEqual({ status: "cancelled" });
    const statusHeaders = statusCalls[0]?.[1]?.headers as
      | Record<string, string>
      | undefined;
    expect(statusHeaders?.Authorization).toBe("Bearer admin-access-1");

    const verifyButton = await screen.findByRole("button", {
      name: "Verify payment #44",
    });
    await user.click(verifyButton);
    expect(await screen.findByText("Payment cannot be verified.")).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Verify payment #44" })).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Verify payment #44" }));
    expect(await screen.findByText("Payment #44 verified: Paid.")).toBeInTheDocument();
    const paymentRow = screen.getByText("Payment #44").closest("tr");
    expect(paymentRow).not.toBeNull();
    if (paymentRow !== null) {
      expect(within(paymentRow).getByText("Paid")).toBeInTheDocument();
    }
    expect(
      screen.queryByRole("button", { name: "Verify payment #44" }),
    ).not.toBeInTheDocument();
    const verifyCalls = callsTo(fetchMock, "/api/v1/admin/payments/44/verify", "POST");
    expect(verifyCalls).toHaveLength(2);
    const verifyHeaders = verifyCalls[0]?.[1]?.headers as
      | Record<string, string>
      | undefined;
    expect(verifyHeaders?.Authorization).toBe("Bearer admin-access-1");
  });

  it("keeps order management available without permission to verify payments", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, {
      role: "admin",
      permissions: ["access_admin_area", "manage_orders"],
    });
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/orders/101" && method === "GET") {
        return Promise.resolve(successResponse(pendingOrder));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/orders/101");

    expect(await screen.findByRole("heading", { name: "Order #101" })).toBeInTheDocument();
    expect(
      screen.getByText("Payment details require the manage payments permission."),
    ).toBeInTheDocument();
    expect(
      screen.getByText(
        "Your administrator account can manage orders but cannot view or verify payments.",
      ),
    ).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Confirm order" })).toBeInTheDocument();
    expect(paymentListRequests(fetchMock)).toHaveLength(0);
    expect(
      screen.queryByRole("button", { name: "Verify payment #44" }),
    ).not.toBeInTheDocument();
  });

  it("denies order management without the orders permission", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, {
      role: "admin",
      permissions: ["access_admin_area", "manage_inventory"],
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/orders");

    expect(await screen.findByRole("heading", { name: "Access denied" })).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/orders", "GET")).toHaveLength(0);
  });

  it("shows a not-found state for unknown orders", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/orders/404" && method === "GET") {
        return Promise.resolve(errorResponse(404, "not_found", "Order not found."));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/orders/404");

    const heading = await screen.findByRole("heading", { name: "Order not found" });
    expect(heading).toBeInTheDocument();
    const card = heading.closest("div");
    expect(card).not.toBeNull();
    if (card !== null) {
      expect(within(card).getByRole("link", { name: "Back to orders" })).toHaveAttribute(
        "href",
        "/orders",
      );
    }
    expect(paymentListRequests(fetchMock)).toHaveLength(0);
  });
});
