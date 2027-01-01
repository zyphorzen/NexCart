export type ApiErrorCode =
  | "bad_request"
  | "validation_failed"
  | "unauthorized"
  | "forbidden"
  | "not_found"
  | "method_not_allowed"
  | "conflict"
  | "rate_limited"
  | "internal_error"
  | "service_unavailable";

export interface ApiErrorDetail {
  field: string;
  message: string;
}

export interface Pagination {
  page: number;
  per_page: number;
  total_items: number;
  total_pages: number;
}

export interface ApiMeta {
  pagination?: Pagination;
}

export interface ApiResponse<T> {
  data: T;
  meta?: ApiMeta;
}

export interface HealthStatus {
  status: string;
  database: string;
}

export type UserRole = "customer" | "admin";

export interface User {
  id: number;
  email: string;
  full_name: string;
  phone: string | null;
  role: UserRole;
  is_active: boolean;
  email_verified_at: string | null;
  created_at: string;
  updated_at: string;
}

export interface AuthTokens {
  token_type: string;
  access_token: string;
  refresh_token: string;
  expires_in: number;
}

export interface AuthSession extends AuthTokens {
  user: User;
}

export interface LoginInput {
  email: string;
  password: string;
}

export type AdminPermission =
  | "access_admin_area"
  | "manage_users"
  | "manage_categories"
  | "manage_products"
  | "manage_inventory"
  | "manage_orders"
  | "manage_payments"
  | "view_analytics";

export interface AdminAccess {
  role: "admin";
  permissions: AdminPermission[];
}
