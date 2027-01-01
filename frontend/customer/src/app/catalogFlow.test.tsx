import { render, screen, waitFor } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { Category, Pagination, Product } from "../api/types";
import { AuthProvider } from "../auth/AuthProvider";
import { authSessionStore } from "../auth/sessionStore";
import { AppRoutes } from "./AppRoutes";

const audioCategory: Category = {
  id: 2,
  parent_id: null,
  name: "Audio",
  slug: "audio",
  description: "Headphones, speakers, and audio accessories.",
  is_active: true,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
};

const homeCategory: Category = {
  id: 3,
  parent_id: null,
  name: "Home",
  slug: "home",
  description: "Comfortable essentials for every room.",
  is_active: true,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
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
      created_at: "2026-01-01T00:00:00Z",
      updated_at: "2026-01-01T00:00:00Z",
    },
    {
      id: 12,
      url: "https://example.com/headphones-side.jpg",
      alt_text: "Aurora Headphones side",
      sort_order: 1,
      created_at: "2026-01-01T00:00:00Z",
      updated_at: "2026-01-01T00:00:00Z",
    },
  ],
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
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
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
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

function requestUrls(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>): URL[] {
  return fetchMock.mock.calls.map(([input]) => new URL(requestUrl(input), "http://localhost"));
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

describe("customer product catalog", () => {
  beforeEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    vi.unstubAllGlobals();
  });

  it("shows categories and featured products on the homepage and searches", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input) => {
      const url = new URL(requestUrl(input), "http://localhost");
      if (url.pathname === "/api/v1/health") {
        return Promise.resolve(successResponse({ status: "ok", database: "up" }));
      }
      if (url.pathname === "/api/v1/categories") {
        return Promise.resolve(successResponse([audioCategory, homeCategory]));
      }
      if (url.pathname === "/api/v1/products") {
        const search = url.searchParams.get("search");
        const items = search === "headphones" ? [headphones] : [headphones, deskLamp];
        return Promise.resolve(
          successResponse(items, { page: 1, per_page: 12, total_items: items.length, total_pages: 1 }),
        );
      }
      throw new Error(`Unexpected request: ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/");
    expect(await screen.findByRole("link", { name: /Audio/u })).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Aurora Headphones" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Featured products" })).toBeInTheDocument();

    await user.type(screen.getByLabelText("Search the catalog"), "headphones");
    await user.click(screen.getByRole("button", { name: "Search" }));

    expect(await screen.findByRole("heading", { name: "Products", level: 1 })).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Aurora Headphones" })).toBeInTheDocument();
    await waitFor(() => {
      const productRequests = requestUrls(fetchMock).filter((url) => url.pathname === "/api/v1/products");
      const lastRequest = productRequests.at(-1);
      expect(lastRequest?.searchParams.get("search")).toBe("headphones");
      expect(lastRequest?.searchParams.get("per_page")).toBe("12");
    });
  });

  it("applies URL filters, sorting, and pagination on the product listing", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input) => {
      const url = new URL(requestUrl(input), "http://localhost");
      if (url.pathname === "/api/v1/categories") {
        return Promise.resolve(successResponse([audioCategory, homeCategory]));
      }
      if (url.pathname === "/api/v1/products") {
        const page = Number(url.searchParams.get("page") ?? "1");
        return Promise.resolve(
          successResponse([deskLamp], { page, per_page: 12, total_items: 30, total_pages: 3 }),
        );
      }
      throw new Error(`Unexpected request: ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp(
      "/products?page=2&search=lamp&category_id=3&min_price=10&max_price=50&sort_by=price&sort_order=asc",
    );

    expect(await screen.findByRole("heading", { name: "Desk Lamp" })).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 3")).toBeInTheDocument();
    const initialRequest = requestUrls(fetchMock)
      .filter((url) => url.pathname === "/api/v1/products")
      .at(-1);
    expect(initialRequest?.searchParams.get("search")).toBe("lamp");
    expect(initialRequest?.searchParams.get("category_id")).toBe("3");
    expect(initialRequest?.searchParams.get("min_price")).toBe("10");
    expect(initialRequest?.searchParams.get("max_price")).toBe("50");
    expect(initialRequest?.searchParams.get("sort_by")).toBe("price");
    expect(initialRequest?.searchParams.get("sort_order")).toBe("asc");
    expect(initialRequest?.searchParams.get("page")).toBe("2");

    await user.click(screen.getByRole("button", { name: "Next" }));
    expect(await screen.findByText("Page 3 of 3")).toBeInTheDocument();
    await waitFor(() => {
      const lastRequest = requestUrls(fetchMock)
        .filter((url) => url.pathname === "/api/v1/products")
        .at(-1);
      expect(lastRequest?.searchParams.get("page")).toBe("3");
    });

    await user.selectOptions(screen.getByLabelText("Sort by"), "price:desc");
    await waitFor(() => {
      const lastRequest = requestUrls(fetchMock)
        .filter((url) => url.pathname === "/api/v1/products")
        .at(-1);
      expect(lastRequest?.searchParams.get("sort_by")).toBe("price");
      expect(lastRequest?.searchParams.get("sort_order")).toBe("desc");
      expect(lastRequest?.searchParams.get("page")).toBe("1");
    });
  });

  it("validates price filters and applies category and text filters", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input) => {
      const url = new URL(requestUrl(input), "http://localhost");
      if (url.pathname === "/api/v1/categories") {
        return Promise.resolve(successResponse([audioCategory, homeCategory]));
      }
      if (url.pathname === "/api/v1/products") {
        return Promise.resolve(
          successResponse([headphones, deskLamp], {
            page: 1,
            per_page: 12,
            total_items: 2,
            total_pages: 1,
          }),
        );
      }
      throw new Error(`Unexpected request: ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products");
    expect(await screen.findByRole("heading", { name: "Aurora Headphones" })).toBeInTheDocument();
    const productRequestCount = requestUrls(fetchMock).filter((url) => url.pathname === "/api/v1/products").length;

    await user.type(screen.getByLabelText("Minimum"), "20");
    await user.type(screen.getByLabelText("Maximum"), "10");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));
    expect(screen.getByText("Maximum price must be at least the minimum price.")).toBeInTheDocument();
    expect(
      requestUrls(fetchMock).filter((url) => url.pathname === "/api/v1/products"),
    ).toHaveLength(productRequestCount);

    await user.clear(screen.getByLabelText("Maximum"));
    await user.type(screen.getByLabelText("Maximum"), "50");
    await user.type(screen.getByLabelText("Search products"), "lamp");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));
    await waitFor(() => {
      const lastRequest = requestUrls(fetchMock)
        .filter((url) => url.pathname === "/api/v1/products")
        .at(-1);
      expect(lastRequest?.searchParams.get("search")).toBe("lamp");
      expect(lastRequest?.searchParams.get("min_price")).toBe("20");
      expect(lastRequest?.searchParams.get("max_price")).toBe("50");
      expect(lastRequest?.searchParams.get("page")).toBe("1");
    });

    await screen.findByRole("option", { name: "Audio" });
    await user.selectOptions(screen.getByLabelText("Category"), "2");
    await waitFor(() => {
      const lastRequest = requestUrls(fetchMock)
        .filter((url) => url.pathname === "/api/v1/products")
        .at(-1);
      expect(lastRequest?.searchParams.get("category_id")).toBe("2");
      expect(lastRequest?.searchParams.get("search")).toBe("lamp");
    });

    await user.click(screen.getByRole("button", { name: "Clear filters" }));
    await waitFor(() => {
      const lastRequest = requestUrls(fetchMock)
        .filter((url) => url.pathname === "/api/v1/products")
        .at(-1);
      expect(lastRequest?.searchParams.get("search")).toBeNull();
      expect(lastRequest?.searchParams.get("category_id")).toBeNull();
      expect(lastRequest?.searchParams.get("min_price")).toBeNull();
    });
  });

  it("renders product details with a switchable image gallery", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input) => {
      const url = new URL(requestUrl(input), "http://localhost");
      if (url.pathname === "/api/v1/products/7") {
        return Promise.resolve(successResponse(headphones));
      }
      throw new Error(`Unexpected request: ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products/7");
    expect(await screen.findByRole("heading", { name: "Aurora Headphones", level: 1 })).toBeInTheDocument();
    expect(screen.getByText("$129.99")).toBeInTheDocument();
    expect(screen.getByText("AUR-001")).toBeInTheDocument();
    expect(screen.getByText("Wireless over-ear headphones with clear sound.")).toBeInTheDocument();
    expect(screen.getByRole("img", { name: "Aurora Headphones front" })).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Show image 2: Aurora Headphones side" }));
    expect(screen.getByRole("img", { name: "Aurora Headphones side" })).toBeInTheDocument();
  });

  it("shows not-found states and retries failed catalog requests", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    let productAttempts = 0;
    fetchMock.mockImplementation((input) => {
      const url = new URL(requestUrl(input), "http://localhost");
      if (url.pathname === "/api/v1/categories") {
        return Promise.resolve(successResponse([audioCategory]));
      }
      if (url.pathname === "/api/v1/products") {
        productAttempts += 1;
        if (productAttempts === 1) {
          return Promise.resolve(errorResponse(503, "service_unavailable", "The service is temporarily unavailable."));
        }
        return Promise.resolve(
          successResponse([deskLamp], { page: 1, per_page: 12, total_items: 1, total_pages: 1 }),
        );
      }
      if (url.pathname === "/api/v1/products/404") {
        return Promise.resolve(errorResponse(404, "not_found", "The requested resource was not found."));
      }
      throw new Error(`Unexpected request: ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    const listing = renderApp("/products");
    expect(await screen.findByRole("alert")).toHaveTextContent("The service is temporarily unavailable.");
    await user.click(screen.getByRole("button", { name: "Try again" }));
    expect(await screen.findByRole("heading", { name: "Desk Lamp" })).toBeInTheDocument();
    listing.unmount();

    const missing = renderApp("/products/404");
    expect(await screen.findByRole("heading", { name: "Product not found" })).toBeInTheDocument();
    missing.unmount();

    const callsBeforeInvalid = fetchMock.mock.calls.length;
    renderApp("/products/not-a-number");
    expect(await screen.findByRole("heading", { name: "Product not found" })).toBeInTheDocument();
    expect(fetchMock.mock.calls.length).toBe(callsBeforeInvalid);
  });

  it("shows an empty state when no products match the filters", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input) => {
      const url = new URL(requestUrl(input), "http://localhost");
      if (url.pathname === "/api/v1/categories") {
        return Promise.resolve(successResponse([audioCategory]));
      }
      if (url.pathname === "/api/v1/products") {
        return Promise.resolve(
          successResponse([], { page: 1, per_page: 12, total_items: 0, total_pages: 0 }),
        );
      }
      throw new Error(`Unexpected request: ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/products?search=missing");
    expect(await screen.findByRole("heading", { name: "No products found" })).toBeInTheDocument();
    expect(screen.getByText("Try a different search term or adjust your filters.")).toBeInTheDocument();
  });
});
