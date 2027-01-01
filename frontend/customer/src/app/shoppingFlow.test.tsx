import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { Address, AuthSession, Cart, CartItem, Order, Product, User } from "../api/types";
import { AuthProvider } from "../auth/AuthProvider";
import { authSessionStore } from "../auth/sessionStore";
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

function lineTotalFor(quantity: number): string {
  return ((12999 * quantity) / 100).toFixed(2);
}

function makeCartItem(quantity: number, overrides: Partial<CartItem> = {}): CartItem {
  return {
    id: 101,
    product_id: headphones.id,
    name: headphones.name,
    slug: headphones.slug,
    sku: headphones.sku,
    price: headphones.price,
    quantity,
    line_total: lineTotalFor(quantity),
    available_quantity: 5,
    is_available: true,
    created_at: createdAt,
    updated_at: updatedAt,
    ...overrides,
  };
}

function makeCart(quantity: number, itemOverrides: Partial<CartItem> = {}): Cart {
  return {
    id: 1,
    user_id: budi.id,
    items: quantity > 0 ? [makeCartItem(quantity, itemOverrides)] : [],
    total_quantity: quantity,
    subtotal: lineTotalFor(quantity),
    created_at: createdAt,
    updated_at: updatedAt,
  };
}

function makeOrder(shippingAddress: Address): Order {
  return {
    id: 55,
    user_id: budi.id,
    status: "pending",
    subtotal: "129.99",
    total_amount: "129.99",
    shipping_address: {
      recipient_name: shippingAddress.recipient_name,
      phone: shippingAddress.phone,
      address_line_1: shippingAddress.address_line_1,
      address_line_2: shippingAddress.address_line_2,
      city: shippingAddress.city,
      state: shippingAddress.state,
      postal_code: shippingAddress.postal_code,
      country_code: shippingAddress.country_code,
    },
    items: [
      {
        id: 301,
        product_id: headphones.id,
        product_name: headphones.name,
        product_slug: headphones.slug,
        product_sku: headphones.sku,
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
  };
}

function mockResponse(status: number, body?: unknown): Response {
  return {
    ok: status >= 200 && status < 300,
    status,
    text: () => Promise.resolve(body === undefined ? "" : JSON.stringify(body)),
  } as Response;
}

function successResponse(data: unknown, status = 200): Response {
  return mockResponse(status, { success: true, data });
}

function errorResponse(status: number, code: string, message: string, details?: unknown[]): Response {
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

function requestBody(init: RequestInit | undefined): unknown {
  if (typeof init?.body !== "string") {
    return null;
  }
  return JSON.parse(init.body) as unknown;
}

function requestRecord(init: RequestInit | undefined): Record<string, unknown> {
  const body = requestBody(init);
  return typeof body === "object" && body !== null ? (body as Record<string, unknown>) : {};
}

function stringField(value: unknown, fallback: string): string {
  return typeof value === "string" ? value : fallback;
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

function callsTo(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>, path: string, method: string) {
  return fetchMock.mock.calls.filter(
    ([input, init]) => requestPath(input) === path && (init?.method ?? "GET") === method,
  );
}

describe("customer shopping flow", () => {
  beforeEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("adds a product to the cart and manages quantities and removal", async () => {
    authSessionStore.setSession(budiSession);
    let currentCart = makeCart(0);
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(currentCart));
      }
      if (path === "/api/v1/products/7" && method === "GET") {
        return Promise.resolve(successResponse(headphones));
      }
      if (path === "/api/v1/cart/items" && method === "POST") {
        const record = requestRecord(init);
        expect(record.product_id).toBe(7);
        const quantity = typeof record.quantity === "number" ? record.quantity : 1;
        currentCart = makeCart(quantity);
        return Promise.resolve(successResponse(currentCart, 201));
      }
      if (path === "/api/v1/cart/items/101" && method === "PATCH") {
        const record = requestRecord(init);
        const quantity = typeof record.quantity === "number" ? record.quantity : 1;
        currentCart = makeCart(quantity);
        return Promise.resolve(successResponse(currentCart));
      }
      if (path === "/api/v1/cart/items/101" && method === "DELETE") {
        currentCart = makeCart(0);
        return Promise.resolve(mockResponse(204));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products/7");
    expect(await screen.findByRole("heading", { name: "Aurora Headphones", level: 1 })).toBeInTheDocument();

    const quantityInput = screen.getByLabelText("Quantity");
    await user.clear(quantityInput);
    await user.type(quantityInput, "2");
    await user.click(screen.getByRole("button", { name: "Add to cart" }));

    expect(await screen.findByRole("link", { name: "View cart" })).toBeInTheDocument();
    const addCalls = callsTo(fetchMock, "/api/v1/cart/items", "POST");
    expect(addCalls).toHaveLength(1);
    expect(requestBody(addCalls[0]?.[1])).toEqual({ product_id: 7, quantity: 2 });
    await waitFor(() => {
      const primaryNav = screen.getByRole("navigation", { name: "Primary" });
      expect(within(primaryNav).getByText("2")).toBeInTheDocument();
    });

    await user.click(screen.getByRole("link", { name: "View cart" }));
    expect(await screen.findByRole("heading", { name: "Your cart", level: 1 })).toBeInTheDocument();
    expect(await screen.findByRole("link", { name: "Aurora Headphones" })).toBeInTheDocument();
    expect(screen.getAllByText("$259.98").length).toBeGreaterThan(0);
    expect(screen.getByLabelText("Quantity for Aurora Headphones")).toHaveValue(2);

    await user.click(screen.getByRole("button", { name: "Increase quantity for Aurora Headphones" }));
    await waitFor(() => {
      const patchCalls = callsTo(fetchMock, "/api/v1/cart/items/101", "PATCH");
      expect(patchCalls).toHaveLength(1);
      expect(requestBody(patchCalls[0]?.[1])).toEqual({ quantity: 3 });
    });
    expect((await screen.findAllByText("$389.97")).length).toBeGreaterThan(0);

    const cartQuantityInput = screen.getByLabelText("Quantity for Aurora Headphones");
    await user.clear(cartQuantityInput);
    await user.type(cartQuantityInput, "1");
    await user.tab();
    await waitFor(() => {
      const patchCalls = callsTo(fetchMock, "/api/v1/cart/items/101", "PATCH");
      expect(patchCalls).toHaveLength(2);
      expect(requestBody(patchCalls[1]?.[1])).toEqual({ quantity: 1 });
    });
    expect((await screen.findAllByText("$129.99")).length).toBeGreaterThan(0);

    await user.click(screen.getByRole("button", { name: "Remove Aurora Headphones from cart" }));
    expect(await screen.findByRole("heading", { name: "Your cart is empty" })).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/cart/items/101", "DELETE")).toHaveLength(1);
  });

  it("checks out with the selected address and shows the order confirmation", async () => {
    authSessionStore.setSession(budiSession);
    let currentCart = makeCart(1);
    const order = makeOrder(officeAddress);
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(currentCart));
      }
      if (path === "/api/v1/users/me/addresses" && method === "GET") {
        return Promise.resolve(successResponse([homeAddress, officeAddress]));
      }
      if (path === "/api/v1/orders" && method === "POST") {
        currentCart = makeCart(0);
        return Promise.resolve(successResponse(order, 201));
      }
      if (path === "/api/v1/orders/55" && method === "GET") {
        return Promise.resolve(successResponse(order));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/checkout");
    expect(await screen.findByRole("heading", { name: "Checkout", level: 1 })).toBeInTheDocument();
    const homeRadio = await screen.findByRole("radio", { name: /Home/u });
    const officeRadio = screen.getByRole("radio", { name: /Office/u });
    expect(homeRadio).toBeChecked();
    expect(officeRadio).not.toBeChecked();

    await user.click(officeRadio);
    expect(officeRadio).toBeChecked();

    await user.click(screen.getByRole("button", { name: "Place order" }));
    expect(await screen.findByRole("heading", { name: "Order confirmed", level: 1 })).toBeInTheDocument();
    expect(screen.getByText(/Order #55 has been placed/u)).toBeInTheDocument();
    expect(screen.getByRole("link", { name: "Aurora Headphones" })).toBeInTheDocument();
    expect(screen.getByText("456 Market Street")).toBeInTheDocument();

    const orderCalls = callsTo(fetchMock, "/api/v1/orders", "POST");
    expect(orderCalls).toHaveLength(1);
    expect(requestBody(orderCalls[0]?.[1])).toEqual({ address_id: officeAddress.id });
    expect(callsTo(fetchMock, "/api/v1/orders/55", "GET")).toHaveLength(1);
    await waitFor(() => {
      expect(callsTo(fetchMock, "/api/v1/cart", "GET").length).toBeGreaterThanOrEqual(2);
    });
  });

  it("creates a shipping address during checkout and validates its fields", async () => {
    authSessionStore.setSession(budiSession);
    let currentCart = makeCart(1);
    const addresses: Address[] = [];
    const order = makeOrder(homeAddress);
    let addressAttempts = 0;
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(currentCart));
      }
      if (path === "/api/v1/users/me/addresses" && method === "GET") {
        return Promise.resolve(successResponse(addresses));
      }
      if (path === "/api/v1/users/me/addresses" && method === "POST") {
        addressAttempts += 1;
        if (addressAttempts === 1) {
          return Promise.resolve(
            errorResponse(422, "validation_failed", "The request contains invalid data.", [
              { field: "postal_code", message: "must be between 1 and 20 characters" },
            ]),
          );
        }
        const record = requestRecord(init);
        const created: Address = {
          id: 33,
          label: stringField(record.label, "Home"),
          recipient_name: stringField(record.recipient_name, ""),
          phone: stringField(record.phone, ""),
          address_line_1: stringField(record.address_line_1, ""),
          address_line_2: typeof record.address_line_2 === "string" ? record.address_line_2 : null,
          city: stringField(record.city, ""),
          state: typeof record.state === "string" ? record.state : null,
          postal_code: stringField(record.postal_code, ""),
          country_code: stringField(record.country_code, ""),
          is_default: record.is_default === true,
          created_at: createdAt,
          updated_at: updatedAt,
        };
        addresses.push(created);
        return Promise.resolve(successResponse(created, 201));
      }
      if (path === "/api/v1/orders" && method === "POST") {
        currentCart = makeCart(0);
        return Promise.resolve(successResponse(order, 201));
      }
      if (path === "/api/v1/orders/55" && method === "GET") {
        return Promise.resolve(successResponse(order));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/checkout");
    expect(await screen.findByRole("heading", { name: "Checkout", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText(/You do not have a saved shipping address yet/u)).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Place order" })).toBeDisabled();

    await user.click(screen.getByRole("button", { name: "Save address" }));
    expect(screen.getByText("Enter a recipient name of 1 to 150 characters.")).toBeInTheDocument();
    expect(screen.getByText("Enter a valid phone number.")).toBeInTheDocument();
    expect(screen.getByText("Enter an address line of 1 to 255 characters.")).toBeInTheDocument();
    expect(screen.getByText("Enter a city of 1 to 100 characters.")).toBeInTheDocument();
    expect(screen.getByText("Enter a postal code of 1 to 20 characters.")).toBeInTheDocument();
    expect(screen.getByText("Enter a two-letter country code.")).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/users/me/addresses", "POST")).toHaveLength(0);

    await user.type(screen.getByLabelText("Recipient name"), "Budi Buyer");
    await user.type(screen.getByLabelText("Phone number"), "+1 555 0100");
    await user.type(screen.getByLabelText("Address line 1"), "  123 Market Street  ");
    await user.type(screen.getByLabelText(/Address line 2/u), "Apt 4B");
    await user.type(screen.getByLabelText("City"), "San Francisco");
    await user.type(screen.getByLabelText(/State/u), "CA");
    await user.type(screen.getByLabelText("Postal code"), "94105");
    await user.type(screen.getByLabelText("Country code"), "us");
    await user.click(screen.getByLabelText("Set as default address"));

    await user.click(screen.getByRole("button", { name: "Save address" }));
    expect(await screen.findByText("must be between 1 and 20 characters")).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Save address" }));

    const homeRadio = await screen.findByRole("radio", { name: /Home/u });
    expect(homeRadio).toBeChecked();
    await waitFor(() => {
      expect(screen.queryByLabelText("Recipient name")).not.toBeInTheDocument();
    });

    const addressPosts = callsTo(fetchMock, "/api/v1/users/me/addresses", "POST");
    expect(addressPosts).toHaveLength(2);
    expect(requestBody(addressPosts[1]?.[1])).toEqual({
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
    });

    await user.click(screen.getByRole("button", { name: "Place order" }));
    expect(await screen.findByRole("heading", { name: "Order confirmed", level: 1 })).toBeInTheDocument();
    const orderCalls = callsTo(fetchMock, "/api/v1/orders", "POST");
    expect(orderCalls).toHaveLength(1);
    expect(requestBody(orderCalls[0]?.[1])).toEqual({ address_id: 33 });
  });

  it("blocks checkout for unavailable items and surfaces order placement failures", async () => {
    authSessionStore.setSession(budiSession);
    let currentCart = makeCart(1, { available_quantity: 0, is_available: false });
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        return Promise.resolve(successResponse(currentCart));
      }
      if (path === "/api/v1/users/me/addresses" && method === "GET") {
        return Promise.resolve(successResponse([homeAddress]));
      }
      if (path === "/api/v1/orders" && method === "POST") {
        return Promise.resolve(
          errorResponse(409, "conflict", "Some items in your cart are no longer available."),
        );
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    const cartView = renderApp("/cart");
    expect(await screen.findByRole("heading", { name: "Your cart", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText("This product is currently unavailable.")).toBeInTheDocument();
    expect(screen.getByRole("button", { name: "Proceed to checkout" })).toBeDisabled();
    cartView.unmount();

    currentCart = makeCart(1);
    renderApp("/checkout");
    expect(await screen.findByRole("heading", { name: "Checkout", level: 1 })).toBeInTheDocument();
    expect(await screen.findByRole("radio", { name: /Home/u })).toBeChecked();
    await user.click(screen.getByRole("button", { name: "Place order" }));
    expect(
      await screen.findByText("Some items in your cart are no longer available."),
    ).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/orders", "POST")).toHaveLength(1);
  });

  it("retries a failed cart load and shows order confirmation not-found states", async () => {
    authSessionStore.setSession(budiSession);
    let cartAttempts = 0;
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(budi));
      }
      if (path === "/api/v1/cart" && method === "GET") {
        cartAttempts += 1;
        if (cartAttempts === 1) {
          return Promise.resolve(
            errorResponse(503, "service_unavailable", "The service is temporarily unavailable."),
          );
        }
        return Promise.resolve(successResponse(makeCart(0)));
      }
      if (path === "/api/v1/orders/404" && method === "GET") {
        return Promise.resolve(errorResponse(404, "not_found", "The requested resource was not found."));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    const cartView = renderApp("/cart");
    expect(await screen.findByText("The service is temporarily unavailable.")).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Try again" }));
    expect(await screen.findByRole("heading", { name: "Your cart is empty" })).toBeInTheDocument();
    cartView.unmount();

    renderApp("/orders/404/confirmation");
    expect(await screen.findByRole("heading", { name: "Order not found", level: 1 })).toBeInTheDocument();
  });

  it("redirects unauthenticated visitors away from the cart", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/cart");
    expect(await screen.findByRole("heading", { name: "Sign in to your account" })).toBeInTheDocument();
    expect(fetchMock).not.toHaveBeenCalled();
  });
});
