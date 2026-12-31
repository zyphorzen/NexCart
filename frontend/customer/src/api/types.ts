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
