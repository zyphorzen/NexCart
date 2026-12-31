import { ApiError, errorCodeForStatus, isApiErrorCode } from "./errors";
import type { ApiErrorDetail, ApiMeta, ApiResponse, Pagination } from "./types";

export type QueryValue = string | number | boolean | undefined;

export interface RequestOptions {
  method?: "GET" | "POST" | "PATCH" | "PUT" | "DELETE";
  body?: unknown;
  query?: Readonly<Record<string, QueryValue>>;
  signal?: AbortSignal;
  headers?: Readonly<Record<string, string>>;
  skipAuth?: boolean;
  skipAuthRefresh?: boolean;
}

export type AccessTokenProvider = () => string | null;
export type TokenRefreshHandler = () => Promise<string | null>;
export type AuthenticationFailureHandler = () => void;

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

function parseNumber(value: unknown): number | undefined {
  return typeof value === "number" && Number.isFinite(value) ? value : undefined;
}

function parsePagination(value: unknown): Pagination | undefined {
  if (!isRecord(value)) {
    return undefined;
  }
  const page = parseNumber(value.page);
  const perPage = parseNumber(value.per_page);
  const totalItems = parseNumber(value.total_items);
  const totalPages = parseNumber(value.total_pages);
  if (page === undefined || perPage === undefined || totalItems === undefined || totalPages === undefined) {
    return undefined;
  }
  return {
    page,
    per_page: perPage,
    total_items: totalItems,
    total_pages: totalPages,
  };
}

function parseMeta(value: unknown): ApiMeta | undefined {
  if (!isRecord(value)) {
    return undefined;
  }
  const pagination = parsePagination(value.pagination);
  return pagination === undefined ? undefined : { pagination };
}

function parseDetails(value: unknown): ApiErrorDetail[] {
  if (!Array.isArray(value)) {
    return [];
  }
  const details: ApiErrorDetail[] = [];
  for (const item of value) {
    if (isRecord(item) && typeof item.field === "string" && typeof item.message === "string") {
      details.push({ field: item.field, message: item.message });
    }
  }
  return details;
}

function joinUrl(baseUrl: string, path: string): string {
  const normalizedBase = baseUrl.replace(/\/+$/u, "");
  const normalizedPath = path.startsWith("/") ? path : `/${path}`;
  return `${normalizedBase}${normalizedPath}`;
}

function appendQuery(url: string, query: Readonly<Record<string, QueryValue>> | undefined): string {
  if (query === undefined) {
    return url;
  }
  const searchParams = new URLSearchParams();
  for (const [key, value] of Object.entries(query)) {
    if (value !== undefined) {
      searchParams.set(key, String(value));
    }
  }
  const queryString = searchParams.toString();
  if (queryString.length === 0) {
    return url;
  }
  return url.includes("?") ? `${url}&${queryString}` : `${url}?${queryString}`;
}

export class ApiClient {
  private readonly baseUrl: string;
  private accessTokenProvider: AccessTokenProvider | null = null;
  private tokenRefreshHandler: TokenRefreshHandler | null = null;
  private authenticationFailureHandler: AuthenticationFailureHandler | null = null;
  private refreshPromise: Promise<string | null> | null = null;

  constructor(baseUrl: string) {
    const normalizedBase = baseUrl.trim().replace(/\/+$/u, "");
    if (normalizedBase.length === 0) {
      throw new Error("API base URL must not be empty.");
    }
    this.baseUrl = normalizedBase;
  }

  setAccessTokenProvider(provider: AccessTokenProvider | null): void {
    this.accessTokenProvider = provider;
  }

  setTokenRefreshHandler(handler: TokenRefreshHandler | null): void {
    this.tokenRefreshHandler = handler;
  }

  setAuthenticationFailureHandler(handler: AuthenticationFailureHandler | null): void {
    this.authenticationFailureHandler = handler;
  }

  async request<T>(path: string, options: RequestOptions = {}): Promise<ApiResponse<T>> {
    const url = appendQuery(joinUrl(this.baseUrl, path), options.query);
    const accessToken =
      options.skipAuth === true ? null : (this.accessTokenProvider?.() ?? null);
    let response = await this.sendRequest(url, options, accessToken);

    if (
      response.status === 401 &&
      options.skipAuth !== true &&
      options.skipAuthRefresh !== true &&
      accessToken !== null &&
      accessToken.length > 0
    ) {
      const refreshedToken = await this.refreshAccessToken();
      if (refreshedToken !== null) {
        response = await this.sendRequest(url, options, refreshedToken);
        if (response.status === 401) {
          this.authenticationFailureHandler?.();
        }
      }
    }

    return this.parseResponse<T>(response);
  }

  get<T>(path: string, options: Omit<RequestOptions, "method" | "body"> = {}): Promise<ApiResponse<T>> {
    return this.request<T>(path, { ...options, method: "GET" });
  }

  post<T>(
    path: string,
    body?: unknown,
    options: Omit<RequestOptions, "method" | "body"> = {},
  ): Promise<ApiResponse<T>> {
    const requestOptions: RequestOptions = { ...options, method: "POST" };
    if (body !== undefined) {
      requestOptions.body = body;
    }
    return this.request<T>(path, requestOptions);
  }

  patch<T>(
    path: string,
    body?: unknown,
    options: Omit<RequestOptions, "method" | "body"> = {},
  ): Promise<ApiResponse<T>> {
    const requestOptions: RequestOptions = { ...options, method: "PATCH" };
    if (body !== undefined) {
      requestOptions.body = body;
    }
    return this.request<T>(path, requestOptions);
  }

  put<T>(
    path: string,
    body?: unknown,
    options: Omit<RequestOptions, "method" | "body"> = {},
  ): Promise<ApiResponse<T>> {
    const requestOptions: RequestOptions = { ...options, method: "PUT" };
    if (body !== undefined) {
      requestOptions.body = body;
    }
    return this.request<T>(path, requestOptions);
  }

  delete<T = void>(path: string, options: Omit<RequestOptions, "method" | "body"> = {}): Promise<ApiResponse<T>> {
    return this.request<T>(path, { ...options, method: "DELETE" });
  }

  private async refreshAccessToken(): Promise<string | null> {
    const handler = this.tokenRefreshHandler;
    if (handler === null) {
      return null;
    }
    if (this.refreshPromise === null) {
      this.refreshPromise = handler()
        .catch(() => null)
        .finally(() => {
          this.refreshPromise = null;
        });
    }
    return this.refreshPromise;
  }

  private async sendRequest(
    url: string,
    options: RequestOptions,
    accessToken: string | null,
  ): Promise<Response> {
    const headers: Record<string, string> = { Accept: "application/json", ...options.headers };
    if (options.body !== undefined) {
      headers["Content-Type"] = "application/json";
    }
    if (options.skipAuth !== true && accessToken !== null && accessToken.length > 0) {
      headers.Authorization = `Bearer ${accessToken}`;
    }

    const init: RequestInit = {
      method: options.method ?? "GET",
      headers,
    };
    if (options.body !== undefined) {
      init.body = JSON.stringify(options.body);
    }
    if (options.signal !== undefined) {
      init.signal = options.signal;
    }

    try {
      return await fetch(url, init);
    } catch (error: unknown) {
      if (error instanceof Error && error.name === "AbortError") {
        throw error;
      }
      throw new ApiError("Unable to reach the server.", {
        status: 0,
        code: "network_error",
        cause: error,
      });
    }
  }

  private async parseResponse<T>(response: Response): Promise<ApiResponse<T>> {
    if (response.status === 204) {
      return { data: undefined as T };
    }

    const rawBody = await response.text();
    let parsed: unknown;
    if (rawBody.length > 0) {
      try {
        parsed = JSON.parse(rawBody) as unknown;
      } catch (error: unknown) {
        throw new ApiError("The server returned an invalid response.", {
          status: response.status,
          code: "invalid_response",
          cause: error,
        });
      }
    }

    if (!response.ok) {
      if (isRecord(parsed) && parsed.success === false && isRecord(parsed.error)) {
        const errorPayload = parsed.error;
        const code = isApiErrorCode(errorPayload.code)
          ? errorPayload.code
          : errorCodeForStatus(response.status);
        const message =
          typeof errorPayload.message === "string" && errorPayload.message.length > 0
            ? errorPayload.message
            : `Request failed with status ${response.status}.`;
        throw new ApiError(message, {
          status: response.status,
          code,
          details: parseDetails(errorPayload.details),
        });
      }
      throw new ApiError(`Request failed with status ${response.status}.`, {
        status: response.status,
        code: errorCodeForStatus(response.status),
      });
    }

    if (!isRecord(parsed) || parsed.success !== true || !("data" in parsed)) {
      throw new ApiError("The server returned an invalid response.", {
        status: response.status,
        code: "invalid_response",
      });
    }

    const meta = parseMeta(parsed.meta);
    if (meta === undefined) {
      return { data: parsed.data as T };
    }
    return { data: parsed.data as T, meta };
  }
}
