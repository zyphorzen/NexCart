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
});
