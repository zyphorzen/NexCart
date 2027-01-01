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
  AdminInventoryListQuery,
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
  CreateInventoryAdjustmentInput,
  CreateProductInput,
  HealthStatus,
  InventoryAdjustment,
  InventoryAdjustmentListQuery,
  InventoryItem,
  InventorySortField,
  LoginInput,
  Pagination,
  Product,
  ProductImage,
  ProductImageInput,
  ProductSortField,
  SortOrder,
  UpdateCategoryInput,
  UpdateInventoryInput,
  UpdateProductInput,
  User,
  UserRole,
} from "./types";
