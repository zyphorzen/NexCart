import { env } from "../config/env";
import { ApiClient } from "./client";

export const apiClient = new ApiClient(env.apiBaseUrl);

export { ApiClient } from "./client";
export type {
  AccessTokenProvider,
  AuthenticationFailureHandler,
  QueryValue,
  RequestOptions,
  TokenRefreshHandler,
} from "./client";
export { ApiError, errorCodeForStatus, isApiErrorCode } from "./errors";
export type { ApiClientErrorCode, ApiErrorOptions } from "./errors";
export type {
  AdminAccess,
  AdminPermission,
  ApiErrorCode,
  ApiErrorDetail,
  ApiMeta,
  ApiResponse,
  AuthSession,
  AuthTokens,
  HealthStatus,
  LoginInput,
  Pagination,
  User,
  UserRole,
} from "./types";
