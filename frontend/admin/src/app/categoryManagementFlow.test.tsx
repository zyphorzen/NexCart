import { render, screen, waitFor } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { AdminAccess, AuthSession, Category, Pagination, User } from "../api/types";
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

const accessoriesCategory: Category = {
  id: 5,
  parent_id: 2,
  name: "Accessories",
  slug: "accessories",
  description: "Cables and chargers.",
  is_active: true,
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

function categoryListRequests(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>) {
  return fetchMock.mock.calls
    .filter(([input, init]) => {
      const url = new URL(requestUrl(input), "http://localhost");
      return (
        url.pathname === "/api/v1/admin/categories" &&
        (init?.method ?? "GET") === "GET" &&
        url.searchParams.get("per_page") !== "100"
      );
    })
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

describe("admin category management", () => {
  beforeEach(() => {
    authSessionStore.setSession(adminSession);
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("creates, edits, and deletes categories while surfacing conflicts", async () => {
    let categories = [audioCategory, accessoriesCategory];
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/categories" && method === "GET") {
        if (url.searchParams.get("per_page") === "100") {
          return Promise.resolve(
            successResponse(categories, {
              page: 1,
              per_page: 100,
              total_items: categories.length,
              total_pages: 1,
            }),
          );
        }
        return Promise.resolve(
          successResponse(categories, {
            page: 1,
            per_page: 10,
            total_items: categories.length,
            total_pages: 1,
          }),
        );
      }
      if (url.pathname === "/api/v1/admin/categories" && method === "POST") {
        const body = requestJson(init);
        const created: Category = {
          id: 9,
          parent_id: body.parent_id === null ? null : Number(body.parent_id),
          name: String(body.name),
          slug: "home-living",
          description: typeof body.description === "string" ? body.description : null,
          is_active: body.is_active === true,
          created_at: timestamp,
          updated_at: timestamp,
        };
        categories = [...categories, created];
        return Promise.resolve(createdResponse(created));
      }
      if (url.pathname === "/api/v1/admin/categories/5" && method === "PATCH") {
        const body = requestJson(init);
        const updated: Category = {
          ...accessoriesCategory,
          name: String(body.name),
          slug: "chargers",
          description: typeof body.description === "string" ? body.description : null,
          parent_id: body.parent_id === null ? null : Number(body.parent_id),
          is_active: body.is_active === true,
          updated_at: timestamp,
        };
        categories = categories.map((category) => (category.id === 5 ? updated : category));
        return Promise.resolve(successResponse(updated));
      }
      if (url.pathname === "/api/v1/admin/categories/2" && method === "DELETE") {
        return Promise.resolve(
          errorResponse(409, "conflict", "Category cannot be deleted while it has children."),
        );
      }
      if (url.pathname === "/api/v1/admin/categories/5" && method === "DELETE") {
        categories = categories.filter((category) => category.id !== 5);
        return Promise.resolve(mockResponse(204));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products/categories");
    expect(await screen.findByRole("heading", { name: "Product categories" })).toBeInTheDocument();
    expect(await screen.findByText("Accessories")).toBeInTheDocument();
    expect(screen.getAllByText("Audio").length).toBeGreaterThan(0);

    await user.click(screen.getByRole("button", { name: "New category" }));
    expect(await screen.findByRole("heading", { name: "New category" })).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Create category" }));
    expect(screen.getByText("Enter a category name of 1 to 100 characters.")).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/categories", "POST")).toHaveLength(0);

    await user.type(screen.getByLabelText("Name"), "Home");
    await user.type(screen.getByLabelText(/^Slug/u), "Home_Living");
    await user.type(screen.getByLabelText(/^Description/u), "Room essentials");
    await user.selectOptions(screen.getByLabelText("Parent category"), "2");
    await user.click(screen.getByRole("button", { name: "Create category" }));

    expect(await screen.findByText("Category created.")).toBeInTheDocument();
    expect(await screen.findByText("Home")).toBeInTheDocument();
    const postCalls = callsTo(fetchMock, "/api/v1/admin/categories", "POST");
    expect(postCalls).toHaveLength(1);
    expect(requestJson(postCalls[0]?.[1])).toEqual({
      name: "Home",
      slug: "Home_Living",
      description: "Room essentials",
      parent_id: 2,
      is_active: true,
    });

    await user.click(screen.getByRole("button", { name: "Edit Accessories" }));
    expect(await screen.findByRole("heading", { name: "Edit category" })).toBeInTheDocument();
    expect(screen.getByLabelText("Name")).toHaveValue("Accessories");
    expect(screen.getByLabelText(/^Slug/u)).toHaveValue("accessories");
    expect(screen.getByLabelText(/^Description/u)).toHaveValue("Cables and chargers.");
    expect(screen.getByLabelText("Parent category")).toHaveValue("2");
    expect(screen.getByLabelText("Active")).toBeChecked();

    const nameInput = screen.getByLabelText("Name");
    await user.clear(nameInput);
    await user.type(nameInput, "Chargers");
    const slugInput = screen.getByLabelText(/^Slug/u);
    await user.clear(slugInput);
    await user.type(slugInput, "Chargers");
    await user.click(screen.getByLabelText("Active"));
    await user.click(screen.getByRole("button", { name: "Save changes" }));

    expect(await screen.findByText("Category updated.")).toBeInTheDocument();
    expect(await screen.findByText("Chargers")).toBeInTheDocument();
    const patchCalls = callsTo(fetchMock, "/api/v1/admin/categories/5", "PATCH");
    expect(patchCalls).toHaveLength(1);
    expect(requestJson(patchCalls[0]?.[1])).toEqual({
      name: "Chargers",
      slug: "Chargers",
      description: "Cables and chargers.",
      parent_id: 2,
      is_active: false,
    });

    await user.click(screen.getByRole("button", { name: "Delete Audio" }));
    await user.click(screen.getByRole("button", { name: "Confirm delete Audio" }));
    expect(await screen.findByRole("alert")).toHaveTextContent(
      "Category cannot be deleted while it has children.",
    );
    expect(screen.getAllByText("Audio").length).toBeGreaterThan(0);

    await user.click(screen.getByRole("button", { name: "Delete Chargers" }));
    await user.click(screen.getByRole("button", { name: "Confirm delete Chargers" }));
    expect(await screen.findByText("Category deleted.")).toBeInTheDocument();
    await waitFor(() => {
      expect(screen.queryByText("Chargers")).not.toBeInTheDocument();
    });
    expect(callsTo(fetchMock, "/api/v1/admin/categories/5", "DELETE")).toHaveLength(1);
  });

  it("synchronizes category filters, sorting, and pagination with the URL", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const url = new URL(requestUrl(input), "http://localhost");
      const method = init?.method ?? "GET";
      if (url.pathname === "/api/v1/admin/categories" && method === "GET") {
        if (url.searchParams.get("per_page") === "100") {
          return Promise.resolve(
            successResponse([audioCategory, accessoriesCategory], {
              page: 1,
              per_page: 100,
              total_items: 2,
              total_pages: 1,
            }),
          );
        }
        const page = Number(url.searchParams.get("page") ?? "1");
        return Promise.resolve(
          successResponse([audioCategory], {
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
      throw new Error(`Unexpected request: ${method} ${url.pathname}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp(
      "/products/categories?page=2&search=audio&is_active=true&sort_by=updated_at&sort_order=desc",
    );

    expect(await screen.findByText("Audio")).toBeInTheDocument();
    expect(screen.getByText("12 categories")).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();
    const initialRequest = categoryListRequests(fetchMock)[0];
    expect(initialRequest?.searchParams.get("page")).toBe("2");
    expect(initialRequest?.searchParams.get("search")).toBe("audio");
    expect(initialRequest?.searchParams.get("is_active")).toBe("true");
    expect(initialRequest?.searchParams.get("sort_by")).toBe("updated_at");
    expect(initialRequest?.searchParams.get("sort_order")).toBe("desc");

    await user.click(screen.getByRole("button", { name: "Previous" }));
    await waitFor(() => {
      const last = categoryListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });

    const searchInput = screen.getByLabelText("Search categories");
    await user.clear(searchInput);
    await user.type(searchInput, "home");
    await user.selectOptions(screen.getByLabelText("Status"), "false");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));
    await waitFor(() => {
      const last = categoryListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("search")).toBe("home");
      expect(last?.searchParams.get("is_active")).toBe("false");
      expect(last?.searchParams.get("page")).toBe("1");
      expect(last?.searchParams.get("sort_by")).toBe("updated_at");
    });

    await user.selectOptions(screen.getByLabelText("Sort by"), "name:asc");
    await waitFor(() => {
      const last = categoryListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("sort_by")).toBe("name");
      expect(last?.searchParams.get("sort_order")).toBe("asc");
      expect(last?.searchParams.get("search")).toBe("home");
      expect(last?.searchParams.get("is_active")).toBe("false");
    });
  });

  it("denies category management without the category permission", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, {
      role: "admin",
      permissions: ["access_admin_area", "manage_products"],
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/products/categories");
    expect(await screen.findByRole("heading", { name: "Access denied" })).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/categories", "GET")).toHaveLength(0);
  });
});
