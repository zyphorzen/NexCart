import { render, screen, waitFor } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { MemoryRouter } from "react-router-dom";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";

import type { AuthSession, Cart, User } from "../api/types";
import { AuthProvider } from "../auth/AuthProvider";
import { AUTH_STORAGE_KEY, authSessionStore } from "../auth/sessionStore";
import { AppRoutes } from "./AppRoutes";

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

function requestBody(init: RequestInit | undefined): unknown {
  if (typeof init?.body !== "string") {
    return null;
  }
  return JSON.parse(init.body) as unknown;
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

describe("customer authentication flow", () => {
  beforeEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
  });

  afterEach(() => {
    authSessionStore.clear();
    window.localStorage.clear();
    vi.unstubAllGlobals();
  });

  it("redirects protected routes to login and returns after signing in", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      if (requestUrl(input) === "/api/v1/auth/login" && init?.method === "POST") {
        return Promise.resolve(mockResponse(200, { success: true, data: budiSession }));
      }
      if (requestUrl(input) === "/api/v1/cart" && init?.method === "GET") {
        return Promise.resolve(mockResponse(200, { success: true, data: emptyCart }));
      }
      throw new Error(`Unexpected request: ${requestUrl(input)}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account");
    expect(await screen.findByRole("heading", { name: "Sign in to your account" })).toBeInTheDocument();

    await user.type(screen.getByLabelText("Email address"), "budi@example.com");
    await user.type(screen.getByLabelText("Password"), "secret-pass");
    await user.click(screen.getByRole("button", { name: "Sign in" }));

    expect(await screen.findByRole("heading", { name: "Welcome, Budi Buyer" })).toBeInTheDocument();
    expect(screen.getByRole("link", { name: "Budi Buyer" })).toBeInTheDocument();

    const loginCall = fetchMock.mock.calls[0];
    expect(loginCall?.[0]).toBe("/api/v1/auth/login");
    expect(requestBody(loginCall?.[1])).toEqual({
      email: "budi@example.com",
      password: "secret-pass",
    });
    expect(loginCall?.[1]?.headers).not.toHaveProperty("Authorization");

    const stored = window.localStorage.getItem(AUTH_STORAGE_KEY);
    expect(stored).not.toBeNull();
    expect(JSON.parse(stored ?? "{}")).toMatchObject({
      accessToken: "access-1",
      refreshToken: "refresh-1",
      user: { id: 7, email: "budi@example.com" },
    });
  });

  it("validates login inputs and surfaces invalid credentials", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      if (requestUrl(input) === "/api/v1/auth/login" && init?.method === "POST") {
        return Promise.resolve(errorResponse(401, "unauthorized", "Invalid email or password."));
      }
      throw new Error(`Unexpected request: ${requestUrl(input)}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/login");
    await user.click(screen.getByRole("button", { name: "Sign in" }));

    expect(screen.getByText("Enter a valid email address.")).toBeInTheDocument();
    expect(screen.getByText("Enter your password.")).toBeInTheDocument();
    expect(fetchMock).not.toHaveBeenCalled();

    await user.type(screen.getByLabelText("Email address"), "budi@example.com");
    await user.type(screen.getByLabelText("Password"), "wrong-password");
    await user.click(screen.getByRole("button", { name: "Sign in" }));

    expect(await screen.findByRole("alert")).toHaveTextContent("Invalid email or password.");
    expect(fetchMock).toHaveBeenCalledTimes(1);
  });

  it("registers a customer account and maps validation errors from the API", async () => {
    const fetchMock = vi.fn<typeof fetch>();
    fetchMock.mockImplementation((input, init) => {
      if (requestUrl(input) === "/api/v1/cart" && init?.method === "GET") {
        return Promise.resolve(mockResponse(200, { success: true, data: emptyCart }));
      }
      if (requestUrl(input) !== "/api/v1/auth/register" || init?.method !== "POST") {
        throw new Error(`Unexpected request: ${requestUrl(input)}`);
      }
      const body = requestBody(init);
      if (
        typeof body === "object" &&
        body !== null &&
        "email" in body &&
        body.email === "taken@example.com"
      ) {
        return Promise.resolve(
          errorResponse(422, "validation_failed", "The request contains invalid data.", [
            { field: "email", message: "must be a valid email address" },
          ]),
        );
      }
      return Promise.resolve(mockResponse(201, { success: true, data: budiSession }));
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/register");
    await user.click(screen.getByRole("button", { name: "Create account" }));
    expect(screen.getByText("Enter your full name.")).toBeInTheDocument();
    expect(screen.getByText("Password must be between 8 and 128 characters.")).toBeInTheDocument();
    expect(fetchMock).not.toHaveBeenCalled();

    await user.type(screen.getByLabelText("Full name"), "Budi Buyer");
    await user.type(screen.getByLabelText("Email address"), "taken@example.com");
    await user.type(screen.getByLabelText(/Phone number/u), "+1 555 0100");
    await user.type(screen.getByLabelText("Password"), "secret-pass");
    await user.click(screen.getByRole("button", { name: "Create account" }));
    expect(await screen.findByText("must be a valid email address")).toBeInTheDocument();

    const emailInput = screen.getByLabelText("Email address");
    await user.clear(emailInput);
    await user.type(emailInput, "budi@example.com");
    await user.click(screen.getByRole("button", { name: "Create account" }));

    expect(await screen.findByRole("heading", { name: "Welcome, Budi Buyer" })).toBeInTheDocument();
    const registerCalls = fetchMock.mock.calls.filter(([input]) => requestUrl(input) === "/api/v1/auth/register");
    expect(registerCalls).toHaveLength(2);
    expect(requestBody(registerCalls[1]?.[1])).toEqual({
      email: "budi@example.com",
      password: "secret-pass",
      full_name: "Budi Buyer",
      phone: "+1 555 0100",
    });
  });

  it("restores a persisted session with token refresh and revokes it on logout", async () => {
    authSessionStore.setSession({ ...budiSession, expires_in: 0 });
    const fetchMock = vi.fn<typeof fetch>();
    let currentUserCalls = 0;
    fetchMock.mockImplementation((input, init) => {
      const url = requestUrl(input);
      if (url === "/api/v1/auth/me" && init?.method === "GET") {
        currentUserCalls += 1;
        const headers = init.headers as Record<string, string> | undefined;
        if (currentUserCalls === 1) {
          expect(headers?.Authorization).toBe("Bearer access-1");
          return Promise.resolve(errorResponse(401, "unauthorized", "Authentication is required."));
        }
        expect(headers?.Authorization).toBe("Bearer access-2");
        return Promise.resolve(mockResponse(200, { success: true, data: budi }));
      }
      if (url === "/api/v1/auth/refresh" && init?.method === "POST") {
        expect(requestBody(init)).toEqual({ refresh_token: "refresh-1" });
        return Promise.resolve(
          mockResponse(200, {
            success: true,
            data: {
              token_type: "Bearer",
              access_token: "access-2",
              refresh_token: "refresh-2",
              expires_in: 900,
            },
          }),
        );
      }
      if (url === "/api/v1/auth/logout" && init?.method === "POST") {
        const headers = init.headers as Record<string, string> | undefined;
        expect(headers?.Authorization).toBe("Bearer access-2");
        expect(requestBody(init)).toEqual({ refresh_token: "refresh-2" });
        return Promise.resolve(mockResponse(204));
      }
      if (url === "/api/v1/cart" && init?.method === "GET") {
        return Promise.resolve(mockResponse(200, { success: true, data: emptyCart }));
      }
      throw new Error(`Unexpected request: ${url}`);
    });
    vi.stubGlobal("fetch", fetchMock);
    const user = userEvent.setup();

    renderApp("/account");
    expect(await screen.findByRole("heading", { name: "Welcome, Budi Buyer" })).toBeInTheDocument();
    await waitFor(() => {
      expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toContain("access-2");
    });
    expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toContain("refresh-2");

    const signOutButtons = screen.getAllByRole("button", { name: "Sign out" });
    const signOutButton = signOutButtons[0];
    if (signOutButton === undefined) {
      throw new Error("Sign out button not found.");
    }
    await user.click(signOutButton);

    expect(await screen.findByRole("heading", { name: "Sign in to your account" })).toBeInTheDocument();
    expect(window.localStorage.getItem(AUTH_STORAGE_KEY)).toBeNull();
    expect(fetchMock).toHaveBeenCalledWith(
      "/api/v1/auth/logout",
      expect.objectContaining({ method: "POST" }),
    );
  });
});
