import type { ApiErrorCode, ApiErrorDetail } from "./types";

export type ApiClientErrorCode = ApiErrorCode | "network_error" | "invalid_response";

export interface ApiErrorOptions {
  status: number;
  code: ApiClientErrorCode;
  details?: readonly ApiErrorDetail[];
  cause?: unknown;
}

const apiErrorCodes: ReadonlySet<string> = new Set<ApiErrorCode>([
  "bad_request",
  "validation_failed",
  "unauthorized",
  "forbidden",
  "not_found",
  "method_not_allowed",
  "conflict",
  "rate_limited",
  "internal_error",
  "service_unavailable",
]);

export function isApiErrorCode(value: unknown): value is ApiErrorCode {
  return typeof value === "string" && apiErrorCodes.has(value);
}

export function errorCodeForStatus(status: number): ApiErrorCode {
  switch (status) {
    case 400:
      return "bad_request";
    case 401:
      return "unauthorized";
    case 403:
      return "forbidden";
    case 404:
      return "not_found";
    case 405:
      return "method_not_allowed";
    case 409:
      return "conflict";
    case 422:
      return "validation_failed";
    case 429:
      return "rate_limited";
    case 503:
      return "service_unavailable";
    default:
      return status >= 500 ? "internal_error" : "bad_request";
  }
}

export class ApiError extends Error {
  readonly status: number;
  readonly code: ApiClientErrorCode;
  readonly details: readonly ApiErrorDetail[];

  constructor(message: string, options: ApiErrorOptions) {
    super(message, options.cause === undefined ? undefined : { cause: options.cause });
    this.name = "ApiError";
    this.status = options.status;
    this.code = options.code;
    this.details = options.details ?? [];
  }
}
