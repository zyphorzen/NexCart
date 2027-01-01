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
  AdminCategoryListQuery,
  AdminPermission,
  AdminProductListQuery,
  ApiErrorCode,
  ApiErrorDetail,
  ApiMeta,
  ApiResponse,
  AuthSession,
  AuthTokens,
  Category,
  CategorySortField,
  CreateCategoryInput,
  CreateProductInput,
  HealthStatus,
  LoginInput,
  Pagination,
  Product,
  ProductImage,
  ProductImageInput,
  ProductSortField,
  SortOrder,
  UpdateCategoryInput,
  UpdateProductInput,
  User,
  UserRole,
} from "./types";
