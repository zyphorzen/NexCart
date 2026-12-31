import { afterEach, describe, expect, it, vi } from "vitest";

import { ApiClient } from "./client";
import { ApiError } from "./errors";

function mockResponse(status: number, body = ""): Response {
  return {
    ok: status >= 200 && status < 300,
    status,
    text: () => Promise.resolve(body),
  } as Response;
}

describe("ApiClient", () => {
  afterEach(() => {
    vi.unstubAllGlobals();
  });

  it("unwraps success envelopes with pagination and appends query parameters", async () => {
    const fetchMock = vi.fn<typeof fetch>().mockResolvedValue(
      mockResponse(
        200,
        JSON.stringify({
          success: true,
          data: [{ id: 1 }],
          meta: { pagination: { page: 2, per_page: 10, total_items: 25, total_pages: 3 } },
        }),
      ),
    );
    vi.stubGlobal("fetch", fetchMock);

    const client = new ApiClient("/api/v1/");
    const response = await client.get<{ id: number }[]>("/products", {
      query: { page: 2, per_page: 10, search: undefined },
    });

    expect(response.data).toEqual([{ id: 1 }]);
    expect(response.meta?.pagination?.total_pages).toBe(3);
    expect(fetchMock).toHaveBeenCalledTimes(1);
    expect(fetchMock).toHaveBeenCalledWith(
      "/api/v1/products?page=2&per_page=10",
      expect.objectContaining({ method: "GET" }),
    );
  });

  it("serializes JSON bodies and attaches bearer tokens when configured", async () => {
    const fetchMock = vi
      .fn<typeof fetch>()
      .mockResolvedValue(mockResponse(201, JSON.stringify({ success: true, data: { id: 9 } })));
    vi.stubGlobal("fetch", fetchMock);

    const client = new ApiClient("/api/v1");
    client.setAccessTokenProvider(() => "token-123");
    await client.post("/payments", { order_id: 5 });

    const call = fetchMock.mock.calls[0];
    expect(call).toBeDefined();
    const init = call?.[1];
    expect(init?.method).toBe("POST");
    expect(init?.body).toBe(JSON.stringify({ order_id: 5 }));
    expect(init?.headers).toMatchObject({
      Accept: "application/json",
      "Content-Type": "application/json",
      Authorization: "Bearer token-123",
    });
  });

  it("returns undefined data for no content responses", async () => {
    vi.stubGlobal("fetch", vi.fn<typeof fetch>().mockResolvedValue(mockResponse(204)));

    const client = new ApiClient("/api/v1");
    const response = await client.delete("/cart/items/4");

    expect(response.data).toBeUndefined();
  });

  it("maps error envelopes to ApiError with code, details, and status", async () => {
    vi.stubGlobal(
      "fetch",
      vi.fn<typeof fetch>().mockResolvedValue(
        mockResponse(
          422,
          JSON.stringify({
            success: false,
            error: {
              code: "validation_failed",
              message: "The request contains invalid data.",
              details: [{ field: "email", message: "must be a valid email address" }],
            },
          }),
        ),
      ),
    );

    const client = new ApiClient("/api/v1");
    const error: unknown = await client.post("/auth/register", { email: "invalid" }).catch((caught: unknown) => caught);

    expect(error).toBeInstanceOf(ApiError);
    expect(error).toMatchObject({
      status: 422,
      code: "validation_failed",
      message: "The request contains invalid data.",
      details: [{ field: "email", message: "must be a valid email address" }],
    });
  });

  it("maps network failures and malformed responses to ApiError", async () => {
    vi.stubGlobal(
      "fetch",
      vi.fn<typeof fetch>().mockRejectedValue(new TypeError("Failed to fetch")),
    );

    const networkClient = new ApiClient("/api/v1");
    await expect(networkClient.get("/health")).rejects.toMatchObject({
      name: "ApiError",
      status: 0,
      code: "network_error",
    });

    vi.stubGlobal("fetch", vi.fn<typeof fetch>().mockResolvedValue(mockResponse(200, "not-json")));
    await expect(networkClient.get("/health")).rejects.toMatchObject({
      name: "ApiError",
      status: 200,
      code: "invalid_response",
    });
  });

  it("refreshes an access token once and retries the original request", async () => {
    const fetchMock = vi
      .fn<typeof fetch>()
      .mockResolvedValueOnce(
        mockResponse(
          401,
          JSON.stringify({ success: false, error: { code: "unauthorized", message: "Authentication is required." } }),
        ),
      )
      .mockResolvedValueOnce(mockResponse(200, JSON.stringify({ success: true, data: { id: 5 } })));
    vi.stubGlobal("fetch", fetchMock);

    const client = new ApiClient("/api/v1");
    const refreshHandler = vi.fn<() => Promise<string | null>>().mockResolvedValue("fresh-token");
    client.setAccessTokenProvider(() => "stale-token");
    client.setTokenRefreshHandler(refreshHandler);

    const response = await client.post("/orders", { address_id: 3 });

    expect(response.data).toEqual({ id: 5 });
    expect(refreshHandler).toHaveBeenCalledTimes(1);
    expect(fetchMock).toHaveBeenCalledTimes(2);
    const retryCall = fetchMock.mock.calls[1];
    expect(retryCall?.[1]?.headers).toMatchObject({
      Authorization: "Bearer fresh-token",
      "Content-Type": "application/json",
    });
    expect(retryCall?.[1]?.body).toBe(JSON.stringify({ address_id: 3 }));
  });

  it("shares a single refresh across concurrent unauthorized requests", async () => {
    const unauthorized = JSON.stringify({
      success: false,
      error: { code: "unauthorized", message: "Authentication is required." },
    });
    const fetchMock = vi
      .fn<typeof fetch>()
      .mockResolvedValueOnce(mockResponse(401, unauthorized))
      .mockResolvedValueOnce(mockResponse(401, unauthorized))
      .mockResolvedValueOnce(mockResponse(200, JSON.stringify({ success: true, data: { id: 1 } })))
      .mockResolvedValueOnce(mockResponse(200, JSON.stringify({ success: true, data: { id: 2 } })));
    vi.stubGlobal("fetch", fetchMock);

    let resolveRefresh: (token: string | null) => void = () => undefined;
    const refreshPromise = new Promise<string | null>((resolve) => {
      resolveRefresh = resolve;
    });
    const refreshHandler = vi.fn<() => Promise<string | null>>().mockReturnValue(refreshPromise);

    const client = new ApiClient("/api/v1");
    client.setAccessTokenProvider(() => "stale-token");
    client.setTokenRefreshHandler(refreshHandler);

    const firstRequest = client.get<{ id: number }>("/cart");
    const secondRequest = client.get<{ id: number }>("/orders");
    await vi.waitFor(() => {
      expect(fetchMock).toHaveBeenCalledTimes(2);
    });
    resolveRefresh("fresh-token");

    const [first, second] = await Promise.all([firstRequest, secondRequest]);
    expect(first.data).toEqual({ id: 1 });
    expect(second.data).toEqual({ id: 2 });
    expect(refreshHandler).toHaveBeenCalledTimes(1);
    expect(fetchMock).toHaveBeenCalledTimes(4);
  });

  it("does not refresh tokens for skipped requests or failed refreshes", async () => {
    const fetchMock = vi
      .fn<typeof fetch>()
      .mockResolvedValueOnce(
        mockResponse(
          401,
          JSON.stringify({ success: false, error: { code: "unauthorized", message: "Invalid email or password." } }),
        ),
      )
      .mockResolvedValueOnce(
        mockResponse(
          401,
          JSON.stringify({ success: false, error: { code: "unauthorized", message: "Authentication is required." } }),
        ),
      );
    vi.stubGlobal("fetch", fetchMock);

    const client = new ApiClient("/api/v1");
    const refreshHandler = vi.fn<() => Promise<string | null>>().mockResolvedValue(null);
    client.setAccessTokenProvider(() => "stale-token");
    client.setTokenRefreshHandler(refreshHandler);

    await expect(
      client.post(
        "/auth/login",
        { email: "buyer@example.com", password: "wrong-password" },
        { skipAuth: true, skipAuthRefresh: true },
      ),
    ).rejects.toMatchObject({ status: 401, code: "unauthorized" });
    expect(refreshHandler).not.toHaveBeenCalled();

    await expect(client.get("/cart")).rejects.toMatchObject({ status: 401, code: "unauthorized" });
    expect(refreshHandler).toHaveBeenCalledTimes(1);
    expect(fetchMock).toHaveBeenCalledTimes(2);
  });

  it("notifies when a request remains unauthorized after refreshing", async () => {
    const unauthorized = JSON.stringify({
      success: false,
      error: { code: "unauthorized", message: "Authentication is required." },
    });
    const fetchMock = vi
      .fn<typeof fetch>()
      .mockResolvedValueOnce(mockResponse(401, unauthorized))
      .mockResolvedValueOnce(mockResponse(401, unauthorized));
    vi.stubGlobal("fetch", fetchMock);

    const client = new ApiClient("/api/v1");
    const refreshHandler = vi.fn<() => Promise<string | null>>().mockResolvedValue("fresh-token");
    const failureHandler = vi.fn();
    client.setAccessTokenProvider(() => "stale-token");
    client.setTokenRefreshHandler(refreshHandler);
    client.setAuthenticationFailureHandler(failureHandler);

    await expect(client.get("/cart")).rejects.toMatchObject({ status: 401, code: "unauthorized" });
    expect(refreshHandler).toHaveBeenCalledTimes(1);
    expect(failureHandler).toHaveBeenCalledTimes(1);
    expect(fetchMock).toHaveBeenCalledTimes(2);
  });
});
