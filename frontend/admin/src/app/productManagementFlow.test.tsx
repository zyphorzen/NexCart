import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type {
  AdminAccess,
  AuthSession,
  Category,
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

const audioCategory: Category = {
  id: 2,
  parent_id: null,
  name: "Audio",
  slug: "audio",
  description: "Headphones and speakers.",
  is_active: true,
  created_at: timestamp,
  updated_at: timestamp,
};

const homeCategory: Category = {
  id: 3,
  parent_id: null,
  name: "Home",
  slug: "home",
  description: "Comfortable essentials.",
  is_active: true,
  created_at: timestamp,
  updated_at: timestamp,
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
  images: [
    {
      id: 11,
      url: "https://example.com/headphones-front.jpg",
      alt_text: "Aurora Headphones front",
      sort_order: 0,
      created_at: timestamp,
      updated_at: timestamp,
    },
    {
      id: 12,
      url: "https://example.com/headphones-side.jpg",
      alt_text: "Aurora Headphones side",
      sort_order: 1,
      created_at: timestamp,
      updated_at: timestamp,
    },
  ],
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
  is_active: false,
  images: [],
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

function callsTo(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>, path: string, method: string) {
  return fetchMock.mock.calls.filter(
    ([input, init]) => requestPath(input) === path && (init?.method ?? "GET") === method,
  );
}

function productsRequests(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>) {
  return fetchMock.mock.calls
    .filter(([input, init]) => requestPath(input) === "/api/v1/admin/products" && (init?.method ?? "GET") === "GET")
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

function mockAdminSession(
  fetchMock: ReturnType<typeof vi.fn<typeof fetch>>,
  categories: Category[],
) {
  const original = fetchMock.getMockImplementation();
  fetchMock.mockImplementation((input, init) => {
    const path = requestPath(input);
    const method = init?.method ?? "GET";
    if (path === "/api/v1/auth/me" && method === "GET") {
      return Promise.resolve(successResponse(admin));
    }
    if (path === "/api/v1/admin/access" && method === "GET") {
      return Promise.resolve(successResponse(fullAccess));
    }
    if (path === "/api/v1/admin/categories" && method === "GET") {
      return Promise.resolve(
        successResponse(categories, {
          page: 1,
          per_page: 100,
          total_items: categories.length,
          total_pages: 1,
        }),
      );
    }
    if (original !== undefined) {
      return original(input, init);
    }
    throw new Error(`Unexpected request: ${method} ${path}`);
  });
}

describe("admin product management", () => {
  beforeEach(() => {
    authSessionStore.setSession(adminSession);
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("lists products, applies filters, paginates, and deletes with confirmation", async () => {
    let products = [headphones, deskLamp];
    const fetchMock = vi.fn<typeof fetch>();
    mockAdminSession(fetchMock, [audioCategory, homeCategory]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/products" && method === "GET") {
        if (url.searchParams.get("page") === "2" && url.searchParams.get("search") === "aurora") {
          return Promise.resolve(
            successResponse([headphones], {
              page: 2,
              per_page: 10,
              total_items: 12,
              total_pages: 2,
            }),
          );
        }
        const search = url.searchParams.get("search");
        const categoryId = url.searchParams.get("category_id");
        const active = url.searchParams.get("is_active");
        const items = products.filter((product) => {
          if (search !== null && !product.name.toLowerCase().includes(search.toLowerCase())) {
            return false;
          }
          if (categoryId !== null && product.category_id !== Number(categoryId)) {
            return false;
          }
          if (active !== null && product.is_active !== (active === "true")) {
            return false;
          }
          return true;
        });
        return Promise.resolve(
          successResponse(items, {
            page: 1,
            per_page: 10,
            total_items: items.length,
            total_pages: 1,
          }),
        );
      }
      if (url.pathname === "/api/v1/admin/products/8" && method === "DELETE") {
        products = products.filter((product) => product.id !== 8);
        return Promise.resolve(mockResponse(204));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp(
      "/products?search=aurora&category_id=2&is_active=true&min_price=100&max_price=200&sort_by=price&sort_order=asc&page=2",
    );

    expect(await screen.findByText("Aurora Headphones")).toBeInTheDocument();
    expect(screen.getAllByText("Audio").length).toBeGreaterThan(0);
    expect(screen.getByText("$129.99")).toBeInTheDocument();
    expect(screen.getByText("12 products")).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();

    const initialRequest = productsRequests(fetchMock)[0];
    expect(initialRequest?.searchParams.get("search")).toBe("aurora");
    expect(initialRequest?.searchParams.get("category_id")).toBe("2");
    expect(initialRequest?.searchParams.get("is_active")).toBe("true");
    expect(initialRequest?.searchParams.get("min_price")).toBe("100");
    expect(initialRequest?.searchParams.get("max_price")).toBe("200");
    expect(initialRequest?.searchParams.get("sort_by")).toBe("price");
    expect(initialRequest?.searchParams.get("sort_order")).toBe("asc");
    expect(initialRequest?.searchParams.get("page")).toBe("2");

    await user.click(screen.getByRole("button", { name: "Previous" }));
    await waitFor(() => {
      const last = productsRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });

    const searchInput = screen.getByLabelText("Search products");
    await user.clear(searchInput);
    await user.type(searchInput, "lamp");
    await user.selectOptions(screen.getByLabelText("Category"), "3");
    await user.selectOptions(screen.getByLabelText("Status"), "false");
    const minPrice = screen.getByLabelText("Minimum");
    await user.clear(minPrice);
    await user.type(minPrice, "10");
    const maxPrice = screen.getByLabelText("Maximum");
    await user.clear(maxPrice);
    await user.type(maxPrice, "50");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));

    expect(await screen.findByText("Desk Lamp")).toBeInTheDocument();
    await waitFor(() => {
      const last = productsRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("search")).toBe("lamp");
      expect(last?.searchParams.get("category_id")).toBe("3");
      expect(last?.searchParams.get("is_active")).toBe("false");
      expect(last?.searchParams.get("min_price")).toBe("10");
      expect(last?.searchParams.get("max_price")).toBe("50");
      expect(last?.searchParams.get("sort_by")).toBe("price");
      expect(last?.searchParams.get("sort_order")).toBe("asc");
      expect(last?.searchParams.get("page")).toBe("1");
    });

    await user.click(screen.getByRole("button", { name: "Delete Desk Lamp" }));
    expect(screen.getByRole("button", { name: "Confirm delete Desk Lamp" })).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Cancel" }));
    expect(screen.queryByRole("button", { name: "Confirm delete Desk Lamp" })).not.toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Delete Desk Lamp" }));
    await user.click(screen.getByRole("button", { name: "Confirm delete Desk Lamp" }));

    expect(await screen.findByText("Product deleted.")).toBeInTheDocument();
    const deleteCalls = callsTo(fetchMock, "/api/v1/admin/products/8", "DELETE");
    expect(deleteCalls).toHaveLength(1);
    const headers = deleteCalls[0]?.[1]?.headers as Record<string, string> | undefined;
    expect(headers?.Authorization).toBe("Bearer admin-access-1");
    expect(await screen.findByText("No products found")).toBeInTheDocument();
  });

  it("creates a product with ordered images and payload validation", async () => {
    let createdProduct: Product | null = null;
    const fetchMock = vi.fn<typeof fetch>();
    mockAdminSession(fetchMock, [audioCategory, homeCategory]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/products" && method === "GET") {
        const items = createdProduct === null ? [] : [createdProduct];
        return Promise.resolve(
          successResponse(items, {
            page: 1,
            per_page: 10,
            total_items: items.length,
            total_pages: 1,
          }),
        );
      }
      if (url.pathname === "/api/v1/admin/products" && method === "POST") {
        const body = requestJson(init);
        createdProduct = {
          id: 99,
          category_id: Number(body.category_id),
          name: String(body.name),
          slug: "aurora-headphones",
          sku: String(body.sku),
          description: typeof body.description === "string" ? body.description : null,
          price: String(body.price),
          is_active: body.is_active === true,
          images: [],
          created_at: timestamp,
          updated_at: timestamp,
        };
        return Promise.resolve(createdResponse(createdProduct));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products/new");
    expect(await screen.findByRole("heading", { name: "New product" })).toBeInTheDocument();
    expect(await screen.findByRole("button", { name: "Create product" })).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Create product" }));
    expect(screen.getByText("Select a category.")).toBeInTheDocument();
    expect(screen.getByText("Enter a product name of 1 to 150 characters.")).toBeInTheDocument();
    expect(screen.getByText("Enter an SKU of 1 to 64 characters.")).toBeInTheDocument();
    expect(screen.getByText("Enter a price from 0 to 9999999999.99 with up to two decimals.")).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/products", "POST")).toHaveLength(0);

    await user.selectOptions(screen.getByLabelText("Category"), "2");
    await user.type(screen.getByLabelText("Name"), "Aurora Headphones");
    await user.type(screen.getByLabelText(/^Slug/u), "Aurora Headphones");
    await user.type(screen.getByLabelText("SKU"), "aur-001");
    await user.type(screen.getByLabelText("Price"), "129.99");
    await user.type(screen.getByLabelText(/^Description/u), "Wireless sound");

    await user.click(screen.getByRole("button", { name: "Add image" }));
    await user.type(screen.getByLabelText("Image 1 URL"), "https://example.com/front.jpg");
    await user.type(screen.getByLabelText(/^Image 1 alt text/u), "Front");
    await user.click(screen.getByRole("button", { name: "Add image" }));
    await user.type(screen.getByLabelText("Image 2 URL"), "https://example.com/side.jpg");
    await user.type(screen.getByLabelText(/^Image 2 alt text/u), "Side");
    await user.click(screen.getByRole("button", { name: "Move image 2 up" }));
    expect(screen.getByLabelText("Image 1 URL")).toHaveValue("https://example.com/side.jpg");
    expect(screen.getByLabelText("Image 2 URL")).toHaveValue("https://example.com/front.jpg");

    await user.click(screen.getByRole("button", { name: "Add image" }));
    await user.type(screen.getByLabelText("Image 3 URL"), "https://example.com/temp.jpg");
    await user.click(screen.getByRole("button", { name: "Remove image 3" }));
    expect(screen.queryByLabelText("Image 3 URL")).not.toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Create product" }));

    expect(await screen.findByRole("heading", { name: "Products", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText("Product created.")).toBeInTheDocument();
    expect(await screen.findByText("Aurora Headphones")).toBeInTheDocument();

    const postCalls = callsTo(fetchMock, "/api/v1/admin/products", "POST");
    expect(postCalls).toHaveLength(1);
    const headers = postCalls[0]?.[1]?.headers as Record<string, string> | undefined;
    expect(headers?.Authorization).toBe("Bearer admin-access-1");
    expect(requestJson(postCalls[0]?.[1])).toEqual({
      category_id: 2,
      name: "Aurora Headphones",
      slug: "Aurora Headphones",
      sku: "AUR-001",
      description: "Wireless sound",
      price: "129.99",
      is_active: true,
      images: [
        { url: "https://example.com/side.jpg", alt_text: "Side" },
        { url: "https://example.com/front.jpg", alt_text: "Front" },
      ],
    });
  });

  it("edits a product, displays server field errors, and saves image changes", async () => {
    let current = headphones;
    let patchAttempts = 0;
    const fetchMock = vi.fn<typeof fetch>();
    mockAdminSession(fetchMock, [audioCategory, homeCategory]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/products/7" && method === "GET") {
        return Promise.resolve(successResponse(current));
      }
      if (url.pathname === "/api/v1/admin/products/7" && method === "PATCH") {
        patchAttempts += 1;
        const body = requestJson(init);
        if (patchAttempts === 1) {
          return Promise.resolve(
            errorResponse(422, "validation_failed", "The request contains invalid data.", [
              { field: "sku", message: "must be unique" },
            ]),
          );
        }
        current = {
          ...current,
          category_id: Number(body.category_id),
          name: String(body.name),
          slug: String(body.slug),
          sku: String(body.sku),
          description: typeof body.description === "string" ? body.description : null,
          price: String(body.price),
          is_active: body.is_active === true,
          images: [
            {
              id: 21,
              url: "https://example.com/new.jpg",
              alt_text: "New view",
              sort_order: 0,
              created_at: timestamp,
              updated_at: timestamp,
            },
            {
              id: 12,
              url: "https://example.com/headphones-side.jpg",
              alt_text: "Aurora Headphones side",
              sort_order: 1,
              created_at: timestamp,
              updated_at: timestamp,
            },
          ],
        };
        return Promise.resolve(successResponse(current));
      }
      if (url.pathname === "/api/v1/admin/products" && method === "GET") {
        return Promise.resolve(
          successResponse([current], {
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

    renderApp("/products/7/edit");
    expect(await screen.findByRole("heading", { name: "Edit product" })).toBeInTheDocument();
    expect(await screen.findByLabelText("Name")).toHaveValue("Aurora Headphones");
    expect(screen.getByLabelText("Category")).toHaveValue("2");
    expect(screen.getByLabelText(/^Slug/u)).toHaveValue("aurora-headphones");
    expect(screen.getByLabelText("SKU")).toHaveValue("AUR-001");
    expect(screen.getByLabelText("Price")).toHaveValue("129.99");
    expect(screen.getByLabelText("Active")).toBeChecked();
    expect(screen.getByLabelText("Image 1 URL")).toHaveValue("https://example.com/headphones-front.jpg");
    expect(screen.getByLabelText("Image 2 URL")).toHaveValue("https://example.com/headphones-side.jpg");

    const nameInput = screen.getByLabelText("Name");
    await user.clear(nameInput);
    await user.type(nameInput, "Aurora Headphones Pro");
    const slugInput = screen.getByLabelText(/^Slug/u);
    await user.clear(slugInput);
    await user.type(slugInput, "aurora-pro");
    const skuInput = screen.getByLabelText("SKU");
    await user.clear(skuInput);
    await user.type(skuInput, "DUP-001");
    const priceInput = screen.getByLabelText("Price");
    await user.clear(priceInput);
    await user.type(priceInput, "149.99");
    const description = screen.getByLabelText(/^Description/u);
    await user.clear(description);
    await user.type(description, "Updated description");
    await user.click(screen.getByLabelText("Active"));

    await user.click(screen.getByRole("button", { name: "Remove image 1" }));
    expect(screen.getByLabelText("Image 1 URL")).toHaveValue("https://example.com/headphones-side.jpg");
    await user.click(screen.getByRole("button", { name: "Add image" }));
    await user.type(screen.getByLabelText("Image 2 URL"), "https://example.com/new.jpg");
    await user.type(screen.getByLabelText(/^Image 2 alt text/u), "New view");
    await user.click(screen.getByRole("button", { name: "Move image 2 up" }));

    await user.click(screen.getByRole("button", { name: "Save changes" }));
    expect(await screen.findByText("must be unique")).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Edit product" })).toBeInTheDocument();

    await user.clear(skuInput);
    await user.type(skuInput, "AUR-002");
    await user.click(screen.getByRole("button", { name: "Save changes" }));

    expect(await screen.findByRole("heading", { name: "Products", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText("Product updated.")).toBeInTheDocument();
    expect(await screen.findByText("Aurora Headphones Pro")).toBeInTheDocument();

    const patchCalls = callsTo(fetchMock, "/api/v1/admin/products/7", "PATCH");
    expect(patchCalls).toHaveLength(2);
    expect(requestJson(patchCalls[1]?.[1])).toEqual({
      category_id: 2,
      name: "Aurora Headphones Pro",
      slug: "aurora-pro",
      sku: "AUR-002",
      description: "Updated description",
      price: "149.99",
      is_active: false,
      images: [
        { url: "https://example.com/new.jpg", alt_text: "New view" },
        {
          url: "https://example.com/headphones-side.jpg",
          alt_text: "Aurora Headphones side",
        },
      ],
    });
  });

  it("shows a conflict error when product deletion is rejected", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    mockAdminSession(fetchMock, [audioCategory, homeCategory]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/products" && method === "GET") {
        return Promise.resolve(
          successResponse([headphones], {
            page: 1,
            per_page: 10,
            total_items: 1,
            total_pages: 1,
          }),
        );
      }
      if (url.pathname === "/api/v1/admin/products/7" && method === "DELETE") {
        return Promise.resolve(
          errorResponse(409, "conflict", "Product cannot be deleted while it is in use."),
        );
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products");
    expect(await screen.findByText("Aurora Headphones")).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Delete Aurora Headphones" }));
    await user.click(screen.getByRole("button", { name: "Confirm delete Aurora Headphones" }));

    expect(await screen.findByRole("alert")).toHaveTextContent(
      "Product cannot be deleted while it is in use.",
    );
    expect(screen.getByText("Aurora Headphones")).toBeInTheDocument();
  });

  it("shows a not-found state for unknown products", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    mockAdminSession(fetchMock, [audioCategory, homeCategory]);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/products/404" && method === "GET") {
        return Promise.resolve(errorResponse(404, "not_found", "Product not found."));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/products/404/edit");
    expect(await screen.findByRole("heading", { name: "Product not found" })).toBeInTheDocument();
    const card = screen.getByRole("heading", { name: "Product not found" }).closest("div");
    if (card !== null) {
      expect(within(card).getByRole("link", { name: "Back to products" })).toHaveAttribute(
        "href",
        "/products",
      );
    }
  });
});
