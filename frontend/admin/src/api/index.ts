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
  AdminOrderListQuery,
  AdminPaymentListQuery,
  AdminPermission,
  AdminProductListQuery,
  AdminUserListQuery,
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
  Order,
  OrderItem,
  OrderSortField,
  OrderStatus,
  Pagination,
  Payment,
  PaymentSortField,
  PaymentStatus,
  Product,
  ProductImage,
  ProductImageInput,
  ProductSortField,
  ShippingAddress,
  SortOrder,
  UpdateCategoryInput,
  UpdateInventoryInput,
  UpdateOrderStatusInput,
  UpdateProductInput,
  UpdateUserInput,
  User,
  UserRole,
  UserSortField,
} from "./types";
