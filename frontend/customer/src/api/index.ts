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
  ApiErrorCode,
  ApiErrorDetail,
  ApiMeta,
  ApiResponse,
  AuthSession,
  AuthTokens,
  Category,
  CategoryListQuery,
  CategorySortField,
  HealthStatus,
  LoginInput,
  Pagination,
  Product,
  ProductImage,
  ProductListQuery,
  ProductSortField,
  RegisterInput,
  SortOrder,
  User,
  UserRole,
} from "./types";
