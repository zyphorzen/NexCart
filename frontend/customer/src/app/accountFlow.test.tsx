import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type {
  Address,
  AuthSession,
  Cart,
  Order,
  Pagination,
  User,
} from "../api/types";
import { AuthProvider } from "../auth/AuthProvider";
import { authSessionStore, AUTH_STORAGE_KEY } from "../auth/sessionStore";
import { AppRoutes } from "./AppRoutes";

const createdAt = "2026-01-01T00:00:00Z";
const updatedAt = "2026-01-01T00:00:00Z";

const budi: User = {
  id: 7,
  email: "budi@example.com",
  full_name: "Budi Buyer",
  phone: "+1 555 0100",
  role: "customer",
  is_active: true,
  email_verified_at: null,
  created_at: createdAt,
  updated_at: updatedAt,
};

const budiSession: AuthSession = {
  token_type: "Bearer",
  access_token: "access-1",
  refresh_token: "refresh-1",
  expires_in: 900,
  user: budi,
};

const emptyCart: Cart = {
  id: 1,
  user_id: budi.id,
  items: [],
  total_quantity: 0,
  subtotal: "0.00",
  created_at: createdAt,
  updated_at: updatedAt,
};

const homeAddress: Address = {
  id: 21,
  label: "Home",
  recipient_name: "Budi Buyer",
  phone: "+1 555 0100",
  address_line_1: "123 Market Street",
  address_line_2: "Apt 4B",
  city: "San Francisco",
  state: "CA",
  postal_code: "94105",
  country_code: "US",
  is_default: true,
  created_at: createdAt,
  updated_at: updatedAt,
};

const officeAddress: Address = {
  id: 22,
  label: "Office",
  recipient_name: "Budi Buyer",
  phone: "+1 555 0100",
  address_line_1: "456 Market Street",
  address_line_2: null,
  city: "San Francisco",
  state: "CA",
  postal_code: "94105",
  country_code: "US",
  is_default: false,
  created_at: createdAt,
  updated_at: updatedAt,
};

function makeOrder(id: number, overrides: Partial<Order> = {}): Order {
  return {
    id,
    user_id: budi.id,
    status: "pending",
    subtotal: "129.99",
    total_amount: "129.99",
    shipping_address: {
      recipient_name: homeAddress.recipient_name,
      phone: homeAddress.phone,
      address_line_1: homeAddress.address_line_1,
      address_line_2: homeAddress.address_line_2,
      city: homeAddress.city,
      state: homeAddress.state,
      postal_code: homeAddress.postal_code,
      country_code: homeAddress.country_code,
    },
    items: [
      {
        id: id * 10 + 1,
        product_id: 7,
        product_name: "Aurora Headphones",
        product_slug: "aurora-headphones",
        product_sku: "AUR-001",
        unit_price: "129.99",
        quantity: 1,
        line_total: "129.99",
        created_at: createdAt,
        updated_at: updatedAt,
      },
    ],
    cancelled_at: null,
    created_at: createdAt,
    updated_at: updatedAt,
    ...overrides,
  };
}

function makePagination(page: number, totalItems: number, totalPages: number): Pagination {
  return { page, per_page: 10, total_items: totalItems, total_pages: totalPages };
}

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

function errorResponse(status: number, code: string, message: string): Response {
  return mockResponse(status, { success: false, error: { code, message } });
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

function requestRecord(init: RequestInit | undefined): Record<string, unknown> {
  if (typeof init?.body !== "string") {
    return {};
  }
  const parsed: unknown = JSON.parse(init.body);
  return typeof parsed === "object" && parsed !== null ? (parsed as Record<string, unknown>) : {};
}

function callsTo(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>, path: string, method: string) {
  return fetchMock.mock.calls.filter(
    ([input, init]) => requestPath(input) === path && (init?.method ?? "GET") === method,
  );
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

describe("customer account", () => {
  beforeEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("updates profile details and keeps the session user in sync", async () => {
    authSessionStore.setSession(budiSession);
    let currentUser = budi;
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(currentUser));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(emptyCart));
      }
      if (path === "/api/v1/users/me" && method === "PATCH") {
        const body = requestRecord(init);
        currentUser = {
          ...currentUser,
          full_name: typeof body.full_name === "string" ? body.full_name : currentUser.full_name,
          email: typeof body.email === "string" ? body.email : currentUser.email,
          phone: typeof body.phone === "string" ? body.phone : null,
          updated_at: updatedAt,
        };
        return Promise.resolve(successResponse(currentUser));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account");
    expect(
      await screen.findByRole("heading", { name: "Welcome, Budi Buyer" }),
    ).toBeInTheDocument();

    const nameInput = screen.getByLabelText("Full name");
    await user.clear(nameInput);
    await user.type(nameInput, "Budi Santoso");
    const emailInput = screen.getByLabelText("Email address");
    await user.clear(emailInput);
    await user.type(emailInput, "budi.santoso@example.com");
    const phoneInput = screen.getByLabelText(/Phone number/u);
    await user.clear(phoneInput);
    await user.click(screen.getByRole("button", { name: "Save profile" }));

    expect(await screen.findByText("Your profile has been updated.")).toBeInTheDocument();
    const patchCalls = callsTo(fetchMock, "/api/v1/users/me", "PATCH");
    expect(patchCalls).toHaveLength(1);
    expect(requestRecord(patchCalls[0]?.[1])).toEqual({
      full_name: "Budi Santoso",
      email: "budi.santoso@example.com",
      phone: null,
    });
    expect(
      await screen.findByRole("heading", { name: "Welcome, Budi Santoso" }),
    ).toBeInTheDocument();
    expect(screen.getByRole("link", { name: "Budi Santoso" })).toBeInTheDocument();
    await waitFor(() => {
      const stored = window.localStorage.getItem(AUTH_STORAGE_KEY);
      expect(stored).not.toBeNull();
      expect(JSON.parse(stored ?? "{}")).toMatchObject({
        user: { full_name: "Budi Santoso", email: "budi.santoso@example.com", phone: null },
      });
    });
  });

  it("creates, edits, defaults, and deletes saved addresses", async () => {
    authSessionStore.setSession(budiSession);
    let addresses: Address[] = [homeAddress, officeAddress];
    let nextAddressId = 23;
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(emptyCart));
      }
      if (path === "/api/v1/users/me/addresses" && method === "GET") {
        return Promise.resolve(successResponse(addresses));
      }
      if (path === "/api/v1/users/me/addresses" && method === "POST") {
        const body = requestRecord(init);
        const created: Address = {
          id: nextAddressId,
          label: typeof body.label === "string" ? body.label : "Home",
          recipient_name: typeof body.recipient_name === "string" ? body.recipient_name : "",
          phone: typeof body.phone === "string" ? body.phone : "",
          address_line_1: typeof body.address_line_1 === "string" ? body.address_line_1 : "",
          address_line_2: typeof body.address_line_2 === "string" ? body.address_line_2 : null,
          city: typeof body.city === "string" ? body.city : "",
          state: typeof body.state === "string" ? body.state : null,
          postal_code: typeof body.postal_code === "string" ? body.postal_code : "",
          country_code: typeof body.country_code === "string" ? body.country_code : "",
          is_default: body.is_default === true,
          created_at: createdAt,
          updated_at: updatedAt,
        };
        nextAddressId += 1;
        if (created.is_default) {
          addresses = addresses.map((address) => ({ ...address, is_default: false }));
        }
        addresses = [...addresses, created];
        return Promise.resolve(createdResponse(created));
      }
      const addressMatch = /^\/api\/v1\/users\/me\/addresses\/(\d+)$/u.exec(path);
      if (addressMatch !== null) {
        const addressId = Number(addressMatch[1]);
        const current = addresses.find((address) => address.id === addressId);
        if (current === undefined) {
          return Promise.resolve(
            errorResponse(404, "not_found", "The requested resource was not found."),
          );
        }
        if (method === "PATCH") {
          const body = requestRecord(init);
          const updated: Address = {
            ...current,
            label: typeof body.label === "string" ? body.label : current.label,
            recipient_name:
              typeof body.recipient_name === "string" ? body.recipient_name : current.recipient_name,
            phone: typeof body.phone === "string" ? body.phone : current.phone,
            address_line_1:
              typeof body.address_line_1 === "string" ? body.address_line_1 : current.address_line_1,
            address_line_2:
              body.address_line_2 === null
                ? null
                : typeof body.address_line_2 === "string"
                  ? body.address_line_2
                  : current.address_line_2,
            city: typeof body.city === "string" ? body.city : current.city,
            state:
              body.state === null
                ? null
                : typeof body.state === "string"
                  ? body.state
                  : current.state,
            postal_code:
              typeof body.postal_code === "string" ? body.postal_code : current.postal_code,
            country_code:
              typeof body.country_code === "string" ? body.country_code : current.country_code,
            is_default:
              typeof body.is_default === "boolean" ? body.is_default : current.is_default,
            updated_at: updatedAt,
          };
          addresses = addresses.map((address) => {
            if (address.id === addressId) {
              return updated;
            }
            return updated.is_default ? { ...address, is_default: false } : address;
          });
          return Promise.resolve(successResponse(updated));
        }
        if (method === "DELETE") {
          addresses = addresses.filter((address) => address.id !== addressId);
          return Promise.resolve(mockResponse(204));
        }
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account/addresses");
    expect(await screen.findByRole("heading", { name: "Addresses" })).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Home" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Office" })).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Add address" }));
    const labelInput = screen.getByLabelText("Label");
    await user.clear(labelInput);
    await user.type(labelInput, "Warehouse");
    await user.type(screen.getByLabelText("Recipient name"), "Budi Buyer");
    await user.type(screen.getByLabelText("Phone number"), "+1 555 0100");
    await user.type(screen.getByLabelText("Address line 1"), "789 Market Street");
    await user.type(screen.getByLabelText("City"), "San Francisco");
    await user.type(screen.getByLabelText(/State/u), "CA");
    await user.type(screen.getByLabelText("Postal code"), "94105");
    await user.type(screen.getByLabelText("Country code"), "us");
    await user.click(screen.getByRole("button", { name: "Save address" }));

    expect(await screen.findByRole("heading", { name: "Warehouse" })).toBeInTheDocument();
    const postCalls = callsTo(fetchMock, "/api/v1/users/me/addresses", "POST");
    expect(postCalls).toHaveLength(1);
    expect(requestRecord(postCalls[0]?.[1])).toEqual({
      label: "Warehouse",
      recipient_name: "Budi Buyer",
      phone: "+1 555 0100",
      address_line_1: "789 Market Street",
      city: "San Francisco",
      state: "CA",
      postal_code: "94105",
      country_code: "US",
      is_default: false,
    });

    const officeCard = screen.getByRole("heading", { name: "Office" }).closest("article");
    expect(officeCard).not.toBeNull();
    await user.click(within(officeCard as HTMLElement).getByRole("button", { name: "Edit" }));
    await user.type(screen.getByLabelText("Label"), " HQ");
    await user.click(screen.getByRole("button", { name: "Save changes" }));

    expect(await screen.findByRole("heading", { name: "Office HQ" })).toBeInTheDocument();
    const editCalls = callsTo(fetchMock, "/api/v1/users/me/addresses/22", "PATCH");
    expect(editCalls).toHaveLength(1);
    expect(requestRecord(editCalls[0]?.[1])).toMatchObject({
      label: "Office HQ",
      address_line_2: null,
      state: "CA",
      is_default: false,
    });

    const officeHqCard = screen.getByRole("heading", { name: "Office HQ" }).closest("article");
    expect(officeHqCard).not.toBeNull();
    await user.click(within(officeHqCard as HTMLElement).getByRole("button", { name: "Set as default" }));
    await waitFor(() => {
      expect(callsTo(fetchMock, "/api/v1/users/me/addresses/22", "PATCH")).toHaveLength(2);
    });
    const defaultCalls = callsTo(fetchMock, "/api/v1/users/me/addresses/22", "PATCH");
    expect(requestRecord(defaultCalls[1]?.[1])).toEqual({ is_default: true });
    await waitFor(() => {
      const refreshedOfficeCard = screen
        .getByRole("heading", { name: "Office HQ" })
        .closest("article");
      expect(refreshedOfficeCard).not.toBeNull();
      expect(within(refreshedOfficeCard as HTMLElement).getByText("Default")).toBeInTheDocument();
    });

    const warehouseCard = screen.getByRole("heading", { name: "Warehouse" }).closest("article");
    expect(warehouseCard).not.toBeNull();
    await user.click(within(warehouseCard as HTMLElement).getByRole("button", { name: "Delete" }));
    await waitFor(() => {
      expect(screen.queryByRole("heading", { name: "Warehouse" })).not.toBeInTheDocument();
    });
    expect(callsTo(fetchMock, "/api/v1/users/me/addresses/23", "DELETE")).toHaveLength(1);
  });

  it("retries failed address loads", async () => {
    authSessionStore.setSession(budiSession);
    let addressAttempts = 0;
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(emptyCart));
      }
      if (path === "/api/v1/users/me/addresses" && method === "GET") {
        addressAttempts += 1;
        if (addressAttempts === 1) {
          return Promise.resolve(
            errorResponse(503, "service_unavailable", "The service is temporarily unavailable."),
          );
        }
        return Promise.resolve(successResponse([homeAddress]));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account/addresses");
    expect(
      await screen.findByText("The service is temporarily unavailable."),
    ).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Try again" }));
    expect(await screen.findByRole("heading", { name: "Home" })).toBeInTheDocument();
  });

  it("filters, sorts, and paginates order history through the URL", async () => {
    authSessionStore.setSession(budiSession);
    const order55 = makeOrder(55);
    const order54 = makeOrder(54, {
      status: "delivered",
      subtotal: "45.00",
      total_amount: "45.00",
      created_at: "2025-12-30T10:00:00Z",
      updated_at: "2025-12-31T10:00:00Z",
      items: [
        {
          id: 541,
          product_id: 8,
          product_name: "Desk Lamp",
          product_slug: "desk-lamp",
          product_sku: "LMP-002",
          unit_price: "45.00",
          quantity: 1,
          line_total: "45.00",
          created_at: createdAt,
          updated_at: updatedAt,
        },
      ],
    });
    const order53 = makeOrder(53, { status: "confirmed" });
    const orderRequests: URL[] = [];
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (url.pathname === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(emptyCart));
      }
      if (url.pathname === "/api/v1/orders" && method === "GET") {
        orderRequests.push(url);
        const page = Number(url.searchParams.get("page") ?? "1");
        const status = url.searchParams.get("status");
        if (status === "cancelled") {
          return Promise.resolve(successResponse([], makePagination(1, 0, 0)));
        }
        if (status === "pending") {
          return Promise.resolve(successResponse([order55], makePagination(1, 1, 1)));
        }
        if (page === 2) {
          return Promise.resolve(successResponse([order53], makePagination(2, 12, 2)));
        }
        return Promise.resolve(
          successResponse([order55, order54], makePagination(1, 12, 2)),
        );
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account/orders");
    expect(await screen.findByRole("heading", { name: "Order history" })).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Order #55" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Order #54" })).toBeInTheDocument();
    expect(screen.getByText("12 orders")).toBeInTheDocument();
    expect(screen.getByText("Page 1 of 2")).toBeInTheDocument();
    expect(orderRequests[0]?.searchParams.get("page")).toBe("1");
    expect(orderRequests[0]?.searchParams.get("per_page")).toBe("10");
    expect(orderRequests[0]?.searchParams.get("sort_by")).toBe("created_at");
    expect(orderRequests[0]?.searchParams.get("sort_order")).toBe("desc");

    await user.click(screen.getByRole("button", { name: "Next" }));
    expect(await screen.findByRole("heading", { name: "Order #53" })).toBeInTheDocument();
    expect(orderRequests.at(-1)?.searchParams.get("page")).toBe("2");
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();

    await user.selectOptions(screen.getByLabelText("Filter by status"), "pending");
    expect(await screen.findByRole("heading", { name: "Order #55" })).toBeInTheDocument();
    expect(screen.getByText("1 order")).toBeInTheDocument();
    expect(screen.queryByText("Page 1 of 2")).not.toBeInTheDocument();
    const pendingRequest = orderRequests.at(-1);
    expect(pendingRequest?.searchParams.get("status")).toBe("pending");
    expect(pendingRequest?.searchParams.get("page")).toBe("1");

    await user.selectOptions(screen.getByLabelText("Sort by"), "total_amount:desc");
    await waitFor(() => {
      expect(orderRequests.at(-1)?.searchParams.get("sort_by")).toBe("total_amount");
    });
    expect(orderRequests.at(-1)?.searchParams.get("sort_order")).toBe("desc");
    expect(orderRequests.at(-1)?.searchParams.get("status")).toBe("pending");
    expect(orderRequests.at(-1)?.searchParams.get("page")).toBe("1");

    await user.selectOptions(screen.getByLabelText("Filter by status"), "cancelled");
    expect(
      await screen.findByRole("heading", { name: "No orders match these filters" }),
    ).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Clear filters" }));
    expect(await screen.findByRole("heading", { name: "Order #54" })).toBeInTheDocument();
    const clearedRequest = orderRequests.at(-1);
    expect(clearedRequest?.searchParams.get("status")).toBeNull();
    expect(clearedRequest?.searchParams.get("sort_by")).toBe("created_at");
    expect(clearedRequest?.searchParams.get("sort_order")).toBe("desc");
    expect(clearedRequest?.searchParams.get("page")).toBe("1");
    expect(screen.getByText("12 orders")).toBeInTheDocument();
  });

  it("shows order tracking and cancels pending orders", async () => {
    authSessionStore.setSession(budiSession);
    const pendingOrder = makeOrder(55);
    const cancelledOrder = makeOrder(55, {
      status: "cancelled",
      cancelled_at: "2026-01-02T00:00:00Z",
      updated_at: "2026-01-02T00:00:00Z",
    });
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(emptyCart));
      }
      if (path === "/api/v1/orders/55" && method === "GET") {
        return Promise.resolve(successResponse(pendingOrder));
      }
      if (path === "/api/v1/orders/55/cancel" && method === "POST") {
        return Promise.resolve(successResponse(cancelledOrder));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account/orders/55");
    expect(await screen.findByRole("heading", { name: "Order #55" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Order tracking" })).toBeInTheDocument();
    expect(screen.getByText("Pending")).toBeInTheDocument();
    const placedStep = screen.getByText("Order placed").closest("li");
    expect(placedStep).not.toBeNull();
    expect(placedStep).toHaveAttribute("aria-current", "step");

    await user.click(screen.getByRole("button", { name: "Cancel order" }));
    expect(await screen.findByText(/This order was cancelled/u)).toBeInTheDocument();
    expect(screen.getByText("Cancelled")).toBeInTheDocument();
    expect(screen.queryByRole("heading", { name: "Order tracking" })).not.toBeInTheDocument();
    expect(screen.queryByRole("heading", { name: "Cancel order" })).not.toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/orders/55/cancel", "POST")).toHaveLength(1);
  });

  it("surfaces cancellation conflicts and missing order details", async () => {
    authSessionStore.setSession(budiSession);
    const pendingOrder = makeOrder(56);
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(emptyCart));
      }
      if (path === "/api/v1/orders/56" && method === "GET") {
        return Promise.resolve(successResponse(pendingOrder));
      }
      if (path === "/api/v1/orders/56/cancel" && method === "POST") {
        return Promise.resolve(
          errorResponse(409, "conflict", "Only pending orders can be cancelled."),
        );
      }
      if (path === "/api/v1/orders/404" && method === "GET") {
        return Promise.resolve(
          errorResponse(404, "not_found", "The requested resource was not found."),
        );
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    const detailView = renderApp("/account/orders/56");
    expect(await screen.findByRole("heading", { name: "Order #56" })).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Cancel order" }));
    expect(await screen.findByRole("alert")).toHaveTextContent(
      "Only pending orders can be cancelled.",
    );
    expect(screen.getByRole("button", { name: "Cancel order" })).toBeEnabled();
    detailView.unmount();

    renderApp("/account/orders/404");
    expect(await screen.findByRole("heading", { name: "Order not found" })).toBeInTheDocument();
  });
});
