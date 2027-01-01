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
  Address,
  ApiErrorCode,
  ApiErrorDetail,
  ApiMeta,
  ApiResponse,
  AuthSession,
  AuthTokens,
  Cart,
  CartItem,
  Category,
  CategoryListQuery,
  CategorySortField,
  CreateAddressInput,
  HealthStatus,
  LoginInput,
  Order,
  OrderItem,
  OrderListQuery,
  OrderSortField,
  OrderStatus,
  Pagination,
  Product,
  ProductImage,
  ProductListQuery,
  ProductSortField,
  RegisterInput,
  ShippingAddress,
  SortOrder,
  UpdateAddressInput,
  UpdateProfileInput,
  User,
  UserRole,
} from "./types";
