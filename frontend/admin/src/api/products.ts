import { apiClient, type QueryValue } from "./index";
import type {
  AdminProductListQuery,
  ApiResponse,
  CreateProductInput,
  Product,
  UpdateProductInput,
} from "./types";

function toQueryRecord(query: AdminProductListQuery): Record<string, QueryValue> {
  const record: Record<string, QueryValue> = {};
  if (query.page !== undefined) {
    record.page = query.page;
  }
  if (query.per_page !== undefined) {
    record.per_page = query.per_page;
  }
  if (query.search !== undefined) {
    record.search = query.search;
  }
  if (query.category_id !== undefined) {
    record.category_id = query.category_id;
  }
  if (query.is_active !== undefined) {
    record.is_active = query.is_active;
  }
  if (query.min_price !== undefined) {
    record.min_price = query.min_price;
  }
  if (query.max_price !== undefined) {
    record.max_price = query.max_price;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function fetchAdminProducts(
  query: AdminProductListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Product[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Product[]>("/admin/products", options);
}

export function fetchAdminProduct(id: number, signal?: AbortSignal): Promise<ApiResponse<Product>> {
  return apiClient.get<Product>("/admin/products/" + String(id), signal === undefined ? {} : { signal });
}

export function createAdminProduct(input: CreateProductInput): Promise<ApiResponse<Product>> {
  return apiClient.post<Product>("/admin/products", input);
}

export function updateAdminProduct(
  id: number,
  input: UpdateProductInput,
): Promise<ApiResponse<Product>> {
  return apiClient.patch<Product>("/admin/products/" + String(id), input);
}

export function deleteAdminProduct(id: number): Promise<ApiResponse<void>> {
  return apiClient.delete<void>("/admin/products/" + String(id));
}
