import { render, screen, waitFor, within } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { AdminAccess, AuthSession, User } from "../api/types";
import { AuthProvider } from "../auth/AuthProvider";
import { AUTH_STORAGE_KEY, authSessionStore } from "../auth/sessionStore";
import { AppRoutes } from "./AppRoutes";

const sari: User = {
  id: 1,
  email: "admin@nexcart.test",
  full_name: "Sari Admin",
  phone: null,
  role: "admin",
  is_active: true,
  email_verified_at: null,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
};

const budi: User = {
  id: 7,
  email: "budi@example.com",
  full_name: "Budi Buyer",
  phone: null,
  role: "customer",
  is_active: true,
  email_verified_at: null,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
};

const sariSession: AuthSession = {
  token_type: "Bearer",
  access_token: "admin-access-1",
  refresh_token: "admin-refresh-1",
  expires_in: 900,
  user: sari,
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

function authorizationHeader(init: RequestInit | undefined): string | undefined {
  const headers = init?.headers as Record<string, string> | undefined;
  return headers?.Authorization;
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

describe("admin authentication flow", () => {
  beforeEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("redirects protected routes to login, signs in an admin, and signs out", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/login" && method === "POST") {
        return Promise.resolve(successResponse(sariSession));
      }
      if (path === "/api/v1/admin/access" && method === "GET") {
        return Promise.resolve(successResponse(fullAccess));
      }
      if (path === "/api/v1/admin/products" && method === "GET") {
        return Promise.resolve(successResponse([]));
      }
      if (path === "/api/v1/admin/categories" && method === "GET") {
        return Promise.resolve(successResponse([]));
      }
      if (path === "/api/v1/health" && method === "GET") {
        return Promise.resolve(successResponse({ status: "ok", database: "up" }));
      }
      if (path === "/api/v1/auth/logout" && method === "POST") {
        return Promise.resolve(mockResponse(204));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/products");
    expect(await screen.findByRole("heading", { name: "Admin sign in" })).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Sign in" }));
    expect(screen.getByText("Enter a valid email address.")).toBeInTheDocument();
    expect(screen.getByText("Enter your password.")).toBeInTheDocument();
    expect(fetchMock).not.toHaveBeenCalled();

    await user.type(screen.getByLabelText("Email address"), "admin@nexcart.test");
    await user.type(screen.getByLabelText("Password"), "admin-secret");
    await user.click(screen.getByRole("button", { name: "Sign in" }));

    expect(await screen.findByRole("heading", { name: "Products", level: 1 })).toBeInTheDocument();
    const loginCalls = callsTo(fetchMock, "/api/v1/auth/login", "POST");
    expect(loginCalls).toHaveLength(1);
    expect(requestBody(loginCalls[0]?.[1])).toEqual({
      email: "admin@nexcart.test",
      password: "admin-secret",
    });
    expect(authorizationHeader(loginCalls[0]?.[1])).toBeUndefined();
    const accessCalls = callsTo(fetchMock, "/api/v1/admin/access", "GET");
    expect(accessCalls).toHaveLength(1);
    expect(authorizationHeader(accessCalls[0]?.[1])).toBe("Bearer admin-access-1");

    const stored = window.localStorage.getItem(AUTH_STORAGE_KEY);
    expect(stored).not.toBeNull();
    expect(JSON.parse(stored ?? "{}")).toMatchObject({
      accessToken: "admin-access-1",
      refreshToken: "admin-refresh-1",
      user: { id: 1, email: "admin@nexcart.test", role: "admin" },
    });

    const navigation = screen.getByRole("navigation", { name: "Admin navigation" });
    for (const label of ["Dashboard", "Products", "Inventory", "Orders", "Customers", "Analytics"]) {
      expect(within(navigation).getByRole("link", { name: label })).toBeInTheDocument();
    }

    await user.click(within(navigation).getByRole("link", { name: "Dashboard" }));
    expect(await screen.findByRole("heading", { name: "Dashboard", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText("Backend connected")).toBeInTheDocument();
    expect(screen.getAllByText("Sari Admin").length).toBeGreaterThan(0);
    expect(screen.getByText("Access admin area")).toBeInTheDocument();
    expect(screen.getByText("Manage orders")).toBeInTheDocument();

    await user.click(screen.getByRole("button", { name: "Sign out" }));
    expect(await screen.findByRole("heading", { name: "Admin sign in" })).toBeInTheDocument();
    expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toBeNull();
    const logoutCalls = callsTo(fetchMock, "/api/v1/auth/logout", "POST");
    expect(logoutCalls).toHaveLength(1);
    expect(requestBody(logoutCalls[0]?.[1])).toEqual({ refresh_token: "admin-refresh-1" });
    expect(authorizationHeader(logoutCalls[0]?.[1])).toBe("Bearer admin-access-1");
  });

  it("rejects customer accounts without storing an admin session", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/login" && method === "POST") {
        return Promise.resolve(
          successResponse({
            ...sariSession,
            user: budi,
          }),
        );
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/login");
    await user.type(screen.getByLabelText("Email address"), "budi@example.com");
    await user.type(screen.getByLabelText("Password"), "secret-pass");
    await user.click(screen.getByRole("button", { name: "Sign in" }));

    expect(await screen.findByRole("alert")).toHaveTextContent(
      "This account does not have admin access.",
    );
    expect(callsTo(fetchMock, "/api/v1/admin/access", "GET")).toHaveLength(0);
    expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toBeNull();
    expect(screen.getByRole("heading", { name: "Admin sign in" })).toBeInTheDocument();
  });

  it("restores a persisted admin session with token refresh", async () => {
    authSessionStore.setSession({ ...sariSession, expires_in: 0 });
    let currentUserCalls = 0;
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        currentUserCalls += 1;
        if (currentUserCalls === 1) {
          expect(authorizationHeader(init)).toBe("Bearer admin-access-1");
          return Promise.resolve(errorResponse(401, "unauthorized", "Authentication is required."));
        }
        expect(authorizationHeader(init)).toBe("Bearer admin-access-2");
        return Promise.resolve(successResponse(sari));
      }
      if (path === "/api/v1/auth/refresh" && method === "POST") {
        expect(requestBody(init)).toEqual({ refresh_token: "admin-refresh-1" });
        return Promise.resolve(
          successResponse({
            token_type: "Bearer",
            access_token: "admin-access-2",
            refresh_token: "admin-refresh-2",
            expires_in: 900,
          }),
        );
      }
      if (path === "/api/v1/admin/access" && method === "GET") {
        expect(authorizationHeader(init)).toBe("Bearer admin-access-2");
        return Promise.resolve(successResponse(fullAccess));
      }
      if (path === "/api/v1/health" && method === "GET") {
        return Promise.resolve(successResponse({ status: "ok", database: "up" }));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/");
    expect(await screen.findByRole("heading", { name: "Dashboard", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText("Backend connected")).toBeInTheDocument();
    expect(currentUserCalls).toBe(2);
    await waitFor(() => {
      expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toContain("admin-access-2");
    });
    expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toContain("admin-refresh-2");
  });

  it("clears a persisted session when admin access is forbidden", async () => {
    authSessionStore.setSession(sariSession);
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(sari));
      }
      if (path === "/api/v1/admin/access" && method === "GET") {
        return Promise.resolve(
          errorResponse(403, "forbidden", "You do not have permission to perform this action."),
        );
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/");
    expect(await screen.findByRole("heading", { name: "Admin sign in" })).toBeInTheDocument();
    expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toBeNull();
  });

  it("shows only navigation allowed by the admin access permissions", async () => {
    authSessionStore.setSession(sariSession);
    const restrictedAccess: AdminAccess = {
      role: "admin",
      permissions: ["access_admin_area", "manage_orders"],
    };
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(sari));
      }
      if (path === "/api/v1/admin/access" && method === "GET") {
        return Promise.resolve(successResponse(restrictedAccess));
      }
      if (path === "/api/v1/health" && method === "GET") {
        return Promise.resolve(successResponse({ status: "ok", database: "up" }));
      }
      if (path === "/api/v1/admin/orders" && method === "GET") {
        return Promise.resolve(successResponse([]));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/");
    expect(await screen.findByRole("heading", { name: "Dashboard", level: 1 })).toBeInTheDocument();
    const navigation = screen.getByRole("navigation", { name: "Admin navigation" });
    expect(within(navigation).getByRole("link", { name: "Dashboard" })).toBeInTheDocument();
    expect(within(navigation).getByRole("link", { name: "Orders" })).toBeInTheDocument();
    expect(within(navigation).queryByRole("link", { name: "Products" })).not.toBeInTheDocument();
    expect(within(navigation).queryByRole("link", { name: "Inventory" })).not.toBeInTheDocument();
    expect(within(navigation).queryByRole("link", { name: "Customers" })).not.toBeInTheDocument();
    expect(within(navigation).queryByRole("link", { name: "Analytics" })).not.toBeInTheDocument();

    await user.click(within(navigation).getByRole("link", { name: "Orders" }));
    expect(await screen.findByRole("heading", { name: "Orders", level: 1 })).toBeInTheDocument();
    expect(await screen.findByText("No orders found")).toBeInTheDocument();
  });

  it("denies restricted module routes without the required permission", async () => {
    authSessionStore.setSession(sariSession);
    const restrictedAccess: AdminAccess = {
      role: "admin",
      permissions: ["access_admin_area", "manage_orders"],
    };
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      const path = requestPath(input);
      const method = init?.method ?? "GET";
      if (path === "/api/v1/auth/me" && method === "GET") {
        return Promise.resolve(successResponse(sari));
      }
      if (path === "/api/v1/admin/access" && method === "GET") {
        return Promise.resolve(successResponse(restrictedAccess));
      }
      throw new Error(`Unexpected request: ${method} ${path}`);
    });
    vi.stubGlobal("fetch", fetchMock);

    renderApp("/products");
    expect(await screen.findByRole("heading", { name: "Access denied", level: 1 })).toBeInTheDocument();
    expect(screen.getByRole("link", { name: "Back to dashboard" })).toHaveAttribute("href", "/");
  });
});
