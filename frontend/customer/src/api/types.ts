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

export interface RegisterInput {
  email: string;
  password: string;
  full_name: string;
  phone?: string;
}

export interface LoginInput {
  email: string;
  password: string;
}

export interface Category {
  id: number;
  parent_id: number | null;
  name: string;
  slug: string;
  description: string | null;
  is_active: boolean;
  created_at: string;
  updated_at: string;
}

export interface ProductImage {
  id: number;
  url: string;
  alt_text: string | null;
  sort_order: number;
  created_at: string;
  updated_at: string;
}

export interface Product {
  id: number;
  category_id: number;
  name: string;
  slug: string;
  sku: string;
  description: string | null;
  price: string;
  is_active: boolean;
  images: ProductImage[];
  created_at: string;
  updated_at: string;
}

export type ProductSortField = "name" | "price" | "created_at" | "updated_at";
export type CategorySortField = "name" | "created_at" | "updated_at";
export type SortOrder = "asc" | "desc";

export interface ProductListQuery {
  page?: number;
  per_page?: number;
  search?: string;
  category_id?: number;
  min_price?: string;
  max_price?: string;
  sort_by?: ProductSortField;
  sort_order?: SortOrder;
}

export interface CategoryListQuery {
  page?: number;
  per_page?: number;
  search?: string;
  parent_id?: number;
  sort_by?: CategorySortField;
  sort_order?: SortOrder;
}
