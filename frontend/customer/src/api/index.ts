import { env } from "../config/env";
import { ApiClient } from "./client";

export const apiClient = new ApiClient(env.apiBaseUrl);

export { ApiClient } from "./client";
export type { AccessTokenProvider, QueryValue, RequestOptions } from "./client";
export { ApiError, errorCodeForStatus, isApiErrorCode } from "./errors";
export type { ApiClientErrorCode, ApiErrorOptions } from "./errors";
export type { ApiErrorCode, ApiErrorDetail, ApiMeta, ApiResponse, HealthStatus, Pagination } from "./types";
