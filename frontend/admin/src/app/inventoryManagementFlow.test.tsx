import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type {
  AdminAccess,
  AuthSession,
  InventoryAdjustment,
  InventoryItem,
  Pagination,
  Product,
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

const headphones: Product = {
  id: 7,
  category_id: 2,
  name: "Aurora Headphones",
  slug: "aurora-headphones",
  sku: "AUR-001",
  description: "Wireless over-ear headphones with clear sound.",
  price: "129.99",
  is_active: true,
  images: [],
  created_at: timestamp,
  updated_at: timestamp,
};

const deskLamp: Product = {
  id: 8,
  category_id: 3,
  name: "Desk Lamp",
  slug: "desk-lamp",
  sku: "LMP-002",
  description: "Adjustable desk lighting.",
  price: "45.00",
  is_active: true,
  images: [],
  created_at: timestamp,
  updated_at: timestamp,
};

const headphonesInventory: InventoryItem = {
  id: 3,
  product_id: 7,
  quantity_on_hand: 10,
  quantity_reserved: 2,
  quantity_available: 8,
  low_stock_threshold: 5,
  is_low_stock: false,
  created_at: timestamp,
  updated_at: timestamp,
};

const lampInventory: InventoryItem = {
  id: 4,
  product_id: 8,
  quantity_on_hand: 3,
  quantity_reserved: 1,
  quantity_available: 2,
  low_stock_threshold: 4,
  is_low_stock: true,
  created_at: timestamp,
  updated_at: timestamp,
};

const initialAdjustment: InventoryAdjustment = {
  id: 1,
  product_id: 7,
  delta: 10,
  quantity_before: 0,
  quantity_after: 10,
  reason: "Initial stock",
  created_at: timestamp,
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

function createdResponse(data: unknown): Response {
  return mockResponse(201, { success: true, data });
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

function inventoryRequests(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>) {
  return fetchMock.mock.calls
    .filter(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/inventory" &&
        (init?.method ?? "GET") === "GET",
    )
    .map(([input]) => new URL(requestUrl(input), "http://localhost"));
}

function adjustmentRequests(
  fetchMock: ReturnType<typeof vi.fn<typeof fetch>>,
  productId: number,
) {
  return fetchMock.mock.calls
    .filter(
      ([input, init]) =>
        requestPath(input) === `/api/v1/admin/inventory/${String(productId)}/adjustments` &&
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
  products: Product[],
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
    if (path === "/api/v1/admin/products" && method === "GET") {
      return Promise.resolve(
        successResponse(products, {
          page: 1,
          per_page: 100,
          total_items: products.length,
          total_pages: 1,
        }),
      );
    }
    throw new Error(`Unexpected request: ${method} ${path}`);
  });
}

describe("admin inventory management", () => {
  beforeEach(() => {
    authSessionStore.setSession(adminSession);
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("lists inventory with product details, low-stock indicators, URL filters, sorting, and pagination", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, [headphones, deskLamp]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/inventory" && method === "GET") {
        if (
          url.searchParams.get("page") === "2" &&
          url.searchParams.get("product_id") === "8" &&
          url.searchParams.get("low_stock") === "true" &&
          url.searchParams.get("sort_by") === "quantity_available" &&
          url.searchParams.get("sort_order") === "asc"
        ) {
          return Promise.resolve(
            successResponse([lampInventory], {
              page: 2,
              per_page: 10,
              total_items: 12,
              total_pages: 2,
            }),
          );
        }
        if (
          url.searchParams.get("product_id") === "7" &&
          url.searchParams.get("low_stock") === "false"
        ) {
          return Promise.resolve(
            successResponse([headphonesInventory], {
              page: 1,
              per_page: 10,
              total_items: 1,
              total_pages: 1,
            }),
          );
        }
        return Promise.resolve(
          successResponse([headphonesInventory], {
            page: 1,
            per_page: 10,
            total_items: 1,
            total_pages: 1,
          }),
        );
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp(
      "/inventory?page=2&product_id=8&low_stock=true&sort_by=quantity_available&sort_order=asc",
    );

    expect(await screen.findByText("Desk Lamp")).toBeInTheDocument();
    expect(screen.getByText("SKU: LMP-002")).toBeInTheDocument();
    expect(screen.getByText("12 inventory items")).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();
    const lampRow = screen.getByText("Desk Lamp").closest("tr");
    expect(lampRow).not.toBeNull();
    if (lampRow !== null) {
      expect(within(lampRow).getByText("Low stock")).toBeInTheDocument();
      expect(within(lampRow).getByText("3")).toBeInTheDocument();
      expect(within(lampRow).getByText("2")).toBeInTheDocument();
      expect(
        within(lampRow).getByRole("link", { name: "Manage inventory for Desk Lamp" }),
      ).toHaveAttribute("href", "/inventory/8");
    }

    const initialRequest = inventoryRequests(fetchMock)[0];
    expect(initialRequest?.searchParams.get("page")).toBe("2");
    expect(initialRequest?.searchParams.get("product_id")).toBe("8");
    expect(initialRequest?.searchParams.get("low_stock")).toBe("true");
    expect(initialRequest?.searchParams.get("sort_by")).toBe("quantity_available");
    expect(initialRequest?.searchParams.get("sort_order")).toBe("asc");

    await user.click(screen.getByRole("button", { name: "Previous" }));
    await waitFor(() => {
      const last = inventoryRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });

    const productIdInput = screen.getByLabelText("Product ID");
    await user.clear(productIdInput);
    await user.type(productIdInput, "7");
    await user.selectOptions(screen.getByLabelText("Stock status"), "false");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));

    expect(await screen.findByText("Aurora Headphones")).toBeInTheDocument();
    await waitFor(() => {
      const last = inventoryRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("product_id")).toBe("7");
      expect(last?.searchParams.get("low_stock")).toBe("false");
      expect(last?.searchParams.get("page")).toBe("1");
      expect(last?.searchParams.get("sort_by")).toBe("quantity_available");
      expect(last?.searchParams.get("sort_order")).toBe("asc");
    });

    await user.selectOptions(screen.getByLabelText("Sort by"), "quantity_on_hand:desc");
    await waitFor(() => {
      const last = inventoryRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("sort_by")).toBe("quantity_on_hand");
      expect(last?.searchParams.get("sort_order")).toBe("desc");
      expect(last?.searchParams.get("product_id")).toBe("7");
      expect(last?.searchParams.get("low_stock")).toBe("false");
    });

    await user.click(screen.getByRole("button", { name: "Clear filters" }));
    await waitFor(() => {
      const last = inventoryRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("product_id")).toBeNull();
      expect(last?.searchParams.get("low_stock")).toBeNull();
      expect(last?.searchParams.get("sort_by")).toBe("updated_at");
      expect(last?.searchParams.get("sort_order")).toBe("desc");
      expect(last?.searchParams.get("page")).toBe("1");
    });
  });

  it("updates thresholds, applies stock adjustments, paginates stock history, and surfaces server errors", async () => {
    let currentInventory = headphonesInventory;
    let adjustments = [initialAdjustment];
    let thresholdPatchAttempts = 0;
    let nextAdjustmentId = 2;
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, [headphones, deskLamp]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/products/7" && method === "GET") {
        return Promise.resolve(successResponse(headphones));
      }
      if (url.pathname === "/api/v1/admin/inventory/7" && method === "GET") {
        return Promise.resolve(successResponse(currentInventory));
      }
      if (url.pathname === "/api/v1/admin/inventory/7" && method === "PATCH") {
        thresholdPatchAttempts += 1;
        if (thresholdPatchAttempts === 1) {
          return Promise.resolve(
            errorResponse(422, "validation_failed", "The request contains invalid data.", [
              { field: "low_stock_threshold", message: "must be within the supported range" },
            ]),
          );
        }
        const body = requestJson(init);
        const threshold = Number(body.low_stock_threshold);
        currentInventory = {
          ...currentInventory,
          low_stock_threshold: threshold,
          is_low_stock: currentInventory.quantity_available <= threshold,
          updated_at: "2026-01-02T00:00:00Z",
        };
        return Promise.resolve(successResponse(currentInventory));
      }
      if (url.pathname === "/api/v1/admin/inventory/7/adjustments" && method === "GET") {
        const page = Number(url.searchParams.get("page") ?? "1");
        return Promise.resolve(
          successResponse(adjustments, {
            page,
            per_page: 10,
            total_items: 12,
            total_pages: 2,
          }),
        );
      }
      if (url.pathname === "/api/v1/admin/inventory/7/adjustments" && method === "POST") {
        const body = requestJson(init);
        const delta = Number(body.delta);
        if (delta === -9) {
          return Promise.resolve(
            errorResponse(409, "conflict", "Insufficient available stock."),
          );
        }
        const before = currentInventory.quantity_on_hand;
        const after = before + delta;
        const adjustment: InventoryAdjustment = {
          id: nextAdjustmentId,
          product_id: 7,
          delta,
          quantity_before: before,
          quantity_after: after,
          reason: typeof body.reason === "string" ? body.reason : null,
          created_at: "2026-01-02T01:00:00Z",
        };
        nextAdjustmentId += 1;
        adjustments = [adjustment, ...adjustments];
        currentInventory = {
          ...currentInventory,
          quantity_on_hand: after,
          quantity_available: after - currentInventory.quantity_reserved,
          is_low_stock:
            after - currentInventory.quantity_reserved <= currentInventory.low_stock_threshold,
          updated_at: "2026-01-02T01:00:00Z",
        };
        return Promise.resolve(createdResponse(adjustment));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/inventory/7");

    expect(
      await screen.findByRole("heading", { name: "Inventory details" }),
    ).toBeInTheDocument();
    expect(await screen.findByText("Aurora Headphones")).toBeInTheDocument();
    expect(await screen.findByText("Initial stock")).toBeInTheDocument();
    expect(screen.getByText("Healthy")).toBeInTheDocument();
    expect(screen.getByText("12 adjustments")).toBeInTheDocument();
    expect(adjustmentRequests(fetchMock, 7)[0]?.searchParams.get("page")).toBe("1");

    const historyNavigation = screen.getByRole("navigation", {
      name: "Stock history pagination",
    });
    await user.click(within(historyNavigation).getByRole("button", { name: "Next" }));
    await waitFor(() => {
      const last = adjustmentRequests(fetchMock, 7).at(-1);
      expect(last?.searchParams.get("page")).toBe("2");
    });
    expect(await screen.findByText("Page 2 of 2")).toBeInTheDocument();
    await user.click(
      within(
        screen.getByRole("navigation", { name: "Stock history pagination" }),
      ).getByRole("button", { name: "Previous" }),
    );
    await waitFor(() => {
      const last = adjustmentRequests(fetchMock, 7).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });

    const thresholdInput = screen.getByLabelText("Low-stock threshold", {
      selector: "input",
    });
    await user.clear(thresholdInput);
    await user.type(thresholdInput, "-1");
    await user.click(screen.getByRole("button", { name: "Save threshold" }));
    expect(
      screen.getByText("Enter a stock threshold from 0 to 1000000000."),
    ).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/inventory/7", "PATCH")).toHaveLength(0);

    await user.clear(thresholdInput);
    await user.type(thresholdInput, "12");
    await user.click(screen.getByRole("button", { name: "Save threshold" }));
    expect(await screen.findByText("must be within the supported range")).toBeInTheDocument();
    expect(screen.queryByText("Low-stock threshold updated.")).not.toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Save threshold" }));
    expect(await screen.findByText("Low-stock threshold updated.")).toBeInTheDocument();
    expect(await screen.findByText("Low stock")).toBeInTheDocument();
    expect(
      screen.getByLabelText("Low-stock threshold", { selector: "input" }),
    ).toHaveValue("12");
    const patchCalls = callsTo(fetchMock, "/api/v1/admin/inventory/7", "PATCH");
    expect(patchCalls).toHaveLength(2);
    const patchHeaders = patchCalls[1]?.[1]?.headers as Record<string, string> | undefined;
    expect(patchHeaders?.Authorization).toBe("Bearer admin-access-1");
    expect(requestJson(patchCalls[1]?.[1])).toEqual({ low_stock_threshold: 12 });

    const deltaInput = screen.getByLabelText("Quantity change");
    await user.click(screen.getByRole("button", { name: "Apply adjustment" }));
    expect(
      screen.getByText("Enter a non-zero whole number between -1000000000 and 1000000000."),
    ).toBeInTheDocument();
    expect(
      callsTo(fetchMock, "/api/v1/admin/inventory/7/adjustments", "POST"),
    ).toHaveLength(0);

    await user.type(deltaInput, "-9");
    await user.type(screen.getByLabelText(/^Reason/u), "Damaged units");
    await user.click(screen.getByRole("button", { name: "Apply adjustment" }));
    expect(await screen.findByText("Insufficient available stock.")).toBeInTheDocument();
    const postCalls = callsTo(fetchMock, "/api/v1/admin/inventory/7/adjustments", "POST");
    expect(postCalls).toHaveLength(1);
    expect(requestJson(postCalls[0]?.[1])).toEqual({
      delta: -9,
      reason: "Damaged units",
    });

    await user.clear(deltaInput);
    await user.type(deltaInput, "-4");
    await user.click(screen.getByRole("button", { name: "Apply adjustment" }));
    expect(await screen.findByText("Stock adjusted.")).toBeInTheDocument();
    expect(await screen.findByText("Damaged units")).toBeInTheDocument();

    const updatedPostCalls = callsTo(
      fetchMock,
      "/api/v1/admin/inventory/7/adjustments",
      "POST",
    );
    expect(updatedPostCalls).toHaveLength(2);
    const postHeaders = updatedPostCalls[1]?.[1]?.headers as
      | Record<string, string>
      | undefined;
    expect(postHeaders?.Authorization).toBe("Bearer admin-access-1");
    expect(requestJson(updatedPostCalls[1]?.[1])).toEqual({
      delta: -4,
      reason: "Damaged units",
    });

    const onHandCard = screen.getByText("On hand").closest("div");
    expect(onHandCard).not.toBeNull();
    if (onHandCard !== null) {
      expect(within(onHandCard).getByText("6")).toBeInTheDocument();
    }
    const availableCard = screen.getByText("Available").closest("div");
    expect(availableCard).not.toBeNull();
    if (availableCard !== null) {
      expect(within(availableCard).getByText("4")).toBeInTheDocument();
    }
  });

  it("denies inventory management without the inventory permission", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, [headphones], {
      role: "admin",
      permissions: ["access_admin_area", "manage_products"],
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/inventory");
    expect(
      await screen.findByRole("heading", { name: "Access denied" }),
    ).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/inventory", "GET")).toHaveLength(0);
  });

  it("shows a not-found state for unknown inventory items", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, [headphones], {
      role: "admin",
      permissions: ["access_admin_area", "manage_inventory"],
    });
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/inventory/404" && method === "GET") {
        return Promise.resolve(errorResponse(404, "not_found", "Product not found."));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/inventory/404");
    const heading = await screen.findByRole("heading", {
      name: "Inventory item not found",
    });
    expect(heading).toBeInTheDocument();
    const card = heading.closest("div");
    expect(card).not.toBeNull();
    if (card !== null) {
      expect(within(card).getByRole("link", { name: "Back to inventory" })).toHaveAttribute(
        "href",
        "/inventory",
      );
    }
  });
});
