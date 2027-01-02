import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { AdminAccess, AuthSession, Pagination, User } from "../api/types";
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

const budi: User = {
  id: 7,
  email: "budi@example.com",
  full_name: "Budi Buyer",
  phone: "+628123456789",
  role: "customer",
  is_active: true,
  email_verified_at: null,
  created_at: timestamp,
  updated_at: timestamp,
};

const inactiveAdmin: User = {
  id: 2,
  email: "rina@example.com",
  full_name: "Rina Operator",
  phone: null,
  role: "admin",
  is_active: false,
  email_verified_at: "2026-01-01T01:00:00Z",
  created_at: timestamp,
  updated_at: "2026-01-01T01:00:00Z",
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

function customerListRequests(fetchMock: ReturnType<typeof vi.fn<typeof fetch>>) {
  return fetchMock.mock.calls
    .filter(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/users" &&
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

describe("admin customer management", () => {
  beforeEach(() => {
    authSessionStore.setSession(adminSession);
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("lists customers with search filters, sorting, and pagination", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/users" && method === "GET") {
        const url = new URL(requestUrl(input), "http://localhost");
        const page = Number(url.searchParams.get("page") ?? "1");
        if (
          url.searchParams.get("role") === "admin" &&
          url.searchParams.get("is_active") === "false"
        ) {
          return Promise.resolve(
            successResponse([inactiveAdmin], {
              page: 1,
              per_page: 10,
              total_items: 1,
              total_pages: 1,
            }),
          );
        }
        return Promise.resolve(
          successResponse([budi], {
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
      "/customers?page=2&search=budi&role=customer&is_active=true&sort_by=email&sort_order=asc",
    );

    expect(await screen.findByText("Budi Buyer")).toBeInTheDocument();
    expect(screen.getByText("budi@example.com")).toBeInTheDocument();
    expect(screen.getByText("+628123456789")).toBeInTheDocument();
    expect(screen.getByText("12 customers")).toBeInTheDocument();
    expect(screen.getByText("Page 2 of 2")).toBeInTheDocument();
    const customerRow = screen.getByText("Budi Buyer").closest("tr");
    expect(customerRow).not.toBeNull();
    if (customerRow !== null) {
      expect(within(customerRow).getByText("Customer")).toBeInTheDocument();
      expect(within(customerRow).getByText("Active")).toBeInTheDocument();
      expect(
        within(customerRow).getByRole("link", { name: "View customer #7" }),
      ).toHaveAttribute("href", "/customers/7");
    }

    const initialRequest = customerListRequests(fetchMock)[0];
    expect(initialRequest?.searchParams.get("page")).toBe("2");
    expect(initialRequest?.searchParams.get("search")).toBe("budi");
    expect(initialRequest?.searchParams.get("role")).toBe("customer");
    expect(initialRequest?.searchParams.get("is_active")).toBe("true");
    expect(initialRequest?.searchParams.get("sort_by")).toBe("email");
    expect(initialRequest?.searchParams.get("sort_order")).toBe("asc");
    const listCall = fetchMock.mock.calls.find(
      ([input, init]) =>
        requestPath(input) === "/api/v1/admin/users" &&
        (init?.method ?? "GET") === "GET",
    );
    const listHeaders = listCall?.[1]?.headers as Record<string, string> | undefined;
    expect(listHeaders?.Authorization).toBe("Bearer admin-access-1");

    await user.click(screen.getByRole("button", { name: "Previous" }));
    await waitFor(() => {
      const last = customerListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("page")).toBe("1");
    });

    await user.clear(screen.getByLabelText("Search customers"));
    await user.type(screen.getByLabelText("Search customers"), "  sari  ");
    await user.selectOptions(screen.getByLabelText("Role"), "admin");
    await user.selectOptions(screen.getByLabelText("Account status"), "false");
    await user.click(screen.getByRole("button", { name: "Apply filters" }));

    expect(await screen.findByText("Rina Operator")).toBeInTheDocument();
    expect(screen.getByText("Not provided")).toBeInTheDocument();
    expect(screen.getByText("1 customer")).toBeInTheDocument();
    await waitFor(() => {
      const last = customerListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("search")).toBe("sari");
      expect(last?.searchParams.get("role")).toBe("admin");
      expect(last?.searchParams.get("is_active")).toBe("false");
      expect(last?.searchParams.get("page")).toBe("1");
      expect(last?.searchParams.get("sort_by")).toBe("email");
      expect(last?.searchParams.get("sort_order")).toBe("asc");
    });
    const adminRow = screen.getByText("Rina Operator").closest("tr");
    expect(adminRow).not.toBeNull();
    if (adminRow !== null) {
      expect(within(adminRow).getByText("Administrator")).toBeInTheDocument();
      expect(within(adminRow).getByText("Inactive")).toBeInTheDocument();
      expect(
        within(adminRow).getByRole("link", { name: "View customer #2" }),
      ).toHaveAttribute("href", "/customers/2");
    }

    await user.selectOptions(screen.getByLabelText("Sort by"), "full_name:desc");
    await waitFor(() => {
      const last = customerListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("sort_by")).toBe("full_name");
      expect(last?.searchParams.get("sort_order")).toBe("desc");
      expect(last?.searchParams.get("role")).toBe("admin");
      expect(last?.searchParams.get("is_active")).toBe("false");
      expect(last?.searchParams.get("search")).toBe("sari");
    });

    await user.click(screen.getByRole("button", { name: "Clear filters" }));
    await waitFor(() => {
      const last = customerListRequests(fetchMock).at(-1);
      expect(last?.searchParams.get("search")).toBeNull();
      expect(last?.searchParams.get("role")).toBeNull();
      expect(last?.searchParams.get("is_active")).toBeNull();
      expect(last?.searchParams.get("sort_by")).toBe("created_at");
      expect(last?.searchParams.get("sort_order")).toBe("desc");
      expect(last?.searchParams.get("page")).toBe("1");
    });
  });

  it("shows error, empty, and stale page states for the customer listing", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    let attempts = 0;
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/users" && method === "GET") {
        attempts += 1;
        if (attempts === 1) {
          return Promise.resolve(
            errorResponse(503, "service_unavailable", "Customers are temporarily unavailable."),
          );
        }
        const url = new URL(requestUrl(input), "http://localhost");
        if (url.searchParams.get("page") === "2") {
          return Promise.resolve(
            successResponse([], {
              page: 2,
              per_page: 10,
              total_items: 5,
              total_pages: 1,
            }),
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

    renderApp("/customers?page=2");

    expect(
      await screen.findByText("Customers are temporarily unavailable."),
    ).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Try again" }));
    expect(await screen.findByText("This page has no customers")).toBeInTheDocument();
    await user.click(screen.getByRole("button", { name: "Return to first page" }));
    expect(await screen.findByText("No customers found")).toBeInTheDocument();
    expect(
      screen.getByText("Customer accounts will appear here after registration."),
    ).toBeInTheDocument();
    expect(attempts).toBe(3);
    expect(customerListRequests(fetchMock).at(-1)?.searchParams.get("page")).toBe("1");
  });

  it("updates customer details, role, and status with server error handling", async () => {
    let currentCustomer = budi;
    let patchAttempts = 0;
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/users/7" && method === "GET") {
        return Promise.resolve(successResponse(currentCustomer));
      }
      if (path === "/api/v1/admin/users/7" && method === "PATCH") {
        patchAttempts += 1;
        if (patchAttempts === 1) {
          return Promise.resolve(errorResponse(409, "conflict", "Email already in use."));
        }
        const body = requestJson(init);
        currentCustomer = {
          ...currentCustomer,
          email: typeof body.email === "string" ? body.email : currentCustomer.email,
          full_name:
            typeof body.full_name === "string" ? body.full_name : currentCustomer.full_name,
          phone:
            body.phone === null
              ? null
              : typeof body.phone === "string"
                ? body.phone
                : currentCustomer.phone,
          role: body.role === "admin" ? "admin" : currentCustomer.role,
          is_active:
            typeof body.is_active === "boolean" ? body.is_active : currentCustomer.is_active,
          updated_at: "2026-01-02T03:00:00Z",
        };
        return Promise.resolve(successResponse(currentCustomer));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/customers/7");

    expect(
      await screen.findByRole("heading", { name: "Customer details" }),
    ).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Customer #7" })).toBeInTheDocument();
    const summary = screen.getByRole("heading", { name: "Customer #7" }).closest("section");
    expect(summary).not.toBeNull();
    if (summary !== null) {
      expect(within(summary).getByText("Budi Buyer")).toBeInTheDocument();
      expect(within(summary).getByText("budi@example.com")).toBeInTheDocument();
      expect(within(summary).getByText("+628123456789")).toBeInTheDocument();
      expect(within(summary).getByText("Not verified")).toBeInTheDocument();
      expect(within(summary).getByText("Customer")).toBeInTheDocument();
      expect(within(summary).getByText("Active")).toBeInTheDocument();
    }

    expect(screen.getByLabelText("Full name")).toHaveValue("Budi Buyer");
    expect(screen.getByLabelText("Email address")).toHaveValue("budi@example.com");
    expect(screen.getByLabelText(/^Phone/u)).toHaveValue("+628123456789");
    expect(screen.getByLabelText("Role")).toHaveValue("customer");
    expect(screen.getByLabelText("Account active")).toBeChecked();

    await user.click(screen.getByRole("button", { name: "Save changes" }));
    expect(
      await screen.findByText("Change at least one field before saving."),
    ).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/users/7", "PATCH")).toHaveLength(0);

    const fullNameInput = screen.getByLabelText("Full name");
    await user.clear(fullNameInput);
    const emailInput = screen.getByLabelText("Email address");
    await user.clear(emailInput);
    await user.type(emailInput, "bad-email");
    await user.click(screen.getByRole("button", { name: "Save changes" }));
    expect(
      await screen.findByText("Enter a full name of 1 to 150 characters."),
    ).toBeInTheDocument();
    expect(screen.getByText("Enter a valid email address.")).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/users/7", "PATCH")).toHaveLength(0);

    await user.type(fullNameInput, "Budi Santoso");
    await user.clear(emailInput);
    await user.type(emailInput, "  Budi.New@Example.com ");
    await user.clear(screen.getByLabelText(/^Phone/u));
    await user.selectOptions(screen.getByLabelText("Role"), "admin");
    await user.click(screen.getByLabelText("Account active"));
    await user.click(screen.getByRole("button", { name: "Save changes" }));

    expect(await screen.findByText("Email already in use.")).toBeInTheDocument();
    const patchCalls = callsTo(fetchMock, "/api/v1/admin/users/7", "PATCH");
    expect(patchCalls).toHaveLength(1);
    expect(requestJson(patchCalls[0]?.[1])).toEqual({
      email: "budi.new@example.com",
      full_name: "Budi Santoso",
      phone: null,
      role: "admin",
      is_active: false,
    });
    const patchHeaders = patchCalls[0]?.[1]?.headers as Record<string, string> | undefined;
    expect(patchHeaders?.Authorization).toBe("Bearer admin-access-1");

    await user.click(screen.getByRole("button", { name: "Save changes" }));
    expect(await screen.findByText("Account updated.")).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/users/7", "PATCH")).toHaveLength(2);

    const updatedSummary = screen
      .getByRole("heading", { name: "Customer #7" })
      .closest("section");
    expect(updatedSummary).not.toBeNull();
    if (updatedSummary !== null) {
      expect(within(updatedSummary).getByText("Budi Santoso")).toBeInTheDocument();
      expect(within(updatedSummary).getByText("budi.new@example.com")).toBeInTheDocument();
      expect(within(updatedSummary).getByText("Administrator")).toBeInTheDocument();
      expect(within(updatedSummary).getByText("Inactive")).toBeInTheDocument();
    }
    expect(screen.getByLabelText("Full name")).toHaveValue("Budi Santoso");
    expect(screen.getByLabelText("Email address")).toHaveValue("budi.new@example.com");
    expect(screen.getByLabelText("Role")).toHaveValue("admin");
    expect(screen.getByLabelText("Account active")).not.toBeChecked();
  });

  it("protects the administrator's own role and status and synchronizes the session", async () => {
    let currentAdmin = admin;
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/users/1" && method === "GET") {
        return Promise.resolve(successResponse(currentAdmin));
      }
      if (path === "/api/v1/admin/users/1" && method === "PATCH") {
        const body = requestJson(init);
        currentAdmin = {
          ...currentAdmin,
          full_name:
            typeof body.full_name === "string" ? body.full_name : currentAdmin.full_name,
          updated_at: "2026-01-02T04:00:00Z",
        };
        return Promise.resolve(successResponse(currentAdmin));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/customers/1");

    expect(await screen.findByRole("heading", { name: "Customer #1" })).toBeInTheDocument();
    expect(
      screen.getByText(
        "You are editing your own administrator account. Your role and account status cannot be changed.",
      ),
    ).toBeInTheDocument();
    expect(screen.getByLabelText("Role")).toBeDisabled();
    expect(screen.getByLabelText("Role")).toHaveValue("admin");
    expect(screen.getByLabelText("Account active")).toBeDisabled();
    expect(screen.getByLabelText("Account active")).toBeChecked();

    const fullNameInput = screen.getByLabelText("Full name");
    await user.clear(fullNameInput);
    await user.type(fullNameInput, "Sari Updated");
    await user.click(screen.getByRole("button", { name: "Save changes" }));

    expect(await screen.findByText("Account updated.")).toBeInTheDocument();
    const patchCalls = callsTo(fetchMock, "/api/v1/admin/users/1", "PATCH");
    expect(patchCalls).toHaveLength(1);
    expect(requestJson(patchCalls[0]?.[1])).toEqual({ full_name: "Sari Updated" });
    expect(authSessionStore.getSession()?.user.full_name).toBe("Sari Updated");
  });

  it("denies customer management without the users permission", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock, {
      role: "admin",
      permissions: ["access_admin_area", "manage_orders"],
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/customers");

    expect(await screen.findByRole("heading", { name: "Access denied" })).toBeInTheDocument();
    expect(callsTo(fetchMock, "/api/v1/admin/users", "GET")).toHaveLength(0);
  });

  it("shows a not-found state for unknown customers", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    installBaseHandlers(fetchMock);
    const base = fetchMock.getMockImplementation();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/admin/users/404" && method === "GET") {
        return Promise.resolve(errorResponse(404, "not_found", "User not found."));
      }
      if (base !== undefined) {
        return base(input, init);
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/customers/404");

    const heading = await screen.findByRole("heading", { name: "Customer not found" });
    expect(heading).toBeInTheDocument();
    const card = heading.closest("div");
    expect(card).not.toBeNull();
    if (card !== null) {
      expect(within(card).getByRole("link", { name: "Back to customers" })).toHaveAttribute(
        "href",
        "/customers",
      );
    }
    expect(
      screen.queryByRole("button", { name: "Save changes" }),
    ).not.toBeInTheDocument();
  });
});
