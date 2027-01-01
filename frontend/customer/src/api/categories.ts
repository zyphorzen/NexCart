import { apiClient, type QueryValue } from "./index";
import type { ApiResponse, Category, CategoryListQuery } from "./types";

function toQueryRecord(query: CategoryListQuery): Record<string, QueryValue> {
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
  if (query.parent_id !== undefined) {
    record.parent_id = query.parent_id;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function fetchCategories(
  query: CategoryListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Category[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Category[]>("/categories", options);
}
