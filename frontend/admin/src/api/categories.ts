import { apiClient, type QueryValue } from "./index";
import type {
  AdminCategoryListQuery,
  ApiResponse,
  Category,
  CreateCategoryInput,
  UpdateCategoryInput,
} from "./types";

function toQueryRecord(query: AdminCategoryListQuery): Record<string, QueryValue> {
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
  if (query.is_active !== undefined) {
    record.is_active = query.is_active;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function fetchAdminCategories(
  query: AdminCategoryListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Category[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Category[]>("/admin/categories", options);
}

export async function fetchAllAdminCategories(signal?: AbortSignal): Promise<Category[]> {
  const categories: Category[] = [];
  let page = 1;
  let totalPages = 1;
  while (page <= totalPages && page <= 100) {
    const response = await fetchAdminCategories(
      { page, per_page: 100, sort_by: "name", sort_order: "asc" },
      signal,
    );
    categories.push(...response.data);
    totalPages = response.meta?.pagination?.total_pages ?? 1;
    if (response.data.length === 0) {
      break;
    }
    page += 1;
  }
  return categories;
}

export function createAdminCategory(input: CreateCategoryInput): Promise<ApiResponse<Category>> {
  return apiClient.post<Category>("/admin/categories", input);
}

export function updateAdminCategory(
  id: number,
  input: UpdateCategoryInput,
): Promise<ApiResponse<Category>> {
  return apiClient.patch<Category>("/admin/categories/" + String(id), input);
}

export function deleteAdminCategory(id: number): Promise<ApiResponse<void>> {
  return apiClient.delete<void>("/admin/categories/" + String(id));
}
