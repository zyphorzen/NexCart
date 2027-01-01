import { apiClient, type QueryValue } from "./index";
import type { ApiResponse, Product, ProductListQuery } from "./types";

function toQueryRecord(query: ProductListQuery): Record<string, QueryValue> {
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

export function fetchProducts(
  query: ProductListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Product[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Product[]>("/products", options);
}

export function fetchProduct(id: number, signal?: AbortSignal): Promise<ApiResponse<Product>> {
  return apiClient.get<Product>(`/products/${id}`, signal === undefined ? {} : { signal });
}
