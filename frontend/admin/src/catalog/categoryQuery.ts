import type {
  AdminCategoryListQuery,
  CategorySortField,
  SortOrder,
} from "../api/types";
import { parsePositiveInteger } from "./productQuery";

export const ADMIN_CATEGORIES_PER_PAGE = 10;
export const MAXIMUM_CATEGORY_PAGE = 1_000_000;

export interface AdminCategoryListParams {
  page: number;
  perPage: number;
  search: string | undefined;
  isActive: boolean | undefined;
  sortBy: CategorySortField;
  sortOrder: SortOrder;
}

export interface CategorySortOption {
  value: string;
  label: string;
  sortBy: CategorySortField;
  sortOrder: SortOrder;
}

export const adminCategorySortOptions: readonly CategorySortOption[] = [
  { value: "name:asc", label: "Name: A to Z", sortBy: "name", sortOrder: "asc" },
  { value: "name:desc", label: "Name: Z to A", sortBy: "name", sortOrder: "desc" },
  { value: "updated_at:desc", label: "Recently updated", sortBy: "updated_at", sortOrder: "desc" },
  { value: "created_at:desc", label: "Newest first", sortBy: "created_at", sortOrder: "desc" },
];

const categorySortFields: readonly CategorySortField[] = ["name", "created_at", "updated_at"];

function parsePage(value: string | null): number {
  const parsed = parsePositiveInteger(value);
  if (parsed === undefined || parsed > MAXIMUM_CATEGORY_PAGE) {
    return 1;
  }
  return parsed;
}

function parseSearch(value: string | null): string | undefined {
  if (value === null) {
    return undefined;
  }
  const trimmed = value.trim().slice(0, 100);
  return trimmed.length > 0 ? trimmed : undefined;
}

function parseActive(value: string | null): boolean | undefined {
  if (value === "true") {
    return true;
  }
  if (value === "false") {
    return false;
  }
  return undefined;
}

function parseSortField(value: string | null): CategorySortField {
  if (value !== null && categorySortFields.includes(value as CategorySortField)) {
    return value as CategorySortField;
  }
  return "name";
}

function parseSortOrder(value: string | null): SortOrder {
  return value === "desc" ? "desc" : "asc";
}

export function categorySortOptionValue(sortBy: CategorySortField, sortOrder: SortOrder): string {
  return `${sortBy}:${sortOrder}`;
}

export function parseCategorySortOption(value: string): {
  sortBy: CategorySortField;
  sortOrder: SortOrder;
} {
  const option = adminCategorySortOptions.find((candidate) => candidate.value === value);
  if (option === undefined) {
    return { sortBy: "name", sortOrder: "asc" };
  }
  return { sortBy: option.sortBy, sortOrder: option.sortOrder };
}

export function parseAdminCategorySearchParams(searchParams: URLSearchParams): AdminCategoryListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ADMIN_CATEGORIES_PER_PAGE,
    search: parseSearch(searchParams.get("search")),
    isActive: parseActive(searchParams.get("is_active")),
    sortBy: parseSortField(searchParams.get("sort_by")),
    sortOrder: parseSortOrder(searchParams.get("sort_order")),
  };
}

export function buildAdminCategoryListQuery(
  params: AdminCategoryListParams,
): AdminCategoryListQuery {
  const query: AdminCategoryListQuery = {
    page: params.page,
    per_page: params.perPage,
    sort_by: params.sortBy,
    sort_order: params.sortOrder,
  };
  if (params.search !== undefined) {
    query.search = params.search;
  }
  if (params.isActive !== undefined) {
    query.is_active = params.isActive;
  }
  return query;
}

export function hasActiveAdminCategoryFilters(params: AdminCategoryListParams): boolean {
  return (
    params.search !== undefined ||
    params.isActive !== undefined ||
    params.sortBy !== "name" ||
    params.sortOrder !== "asc"
  );
}
