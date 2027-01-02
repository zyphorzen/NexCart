import type {
  AdminUserListQuery,
  SortOrder,
  UserRole,
  UserSortField,
} from "../api/types";
import { parsePositiveInteger } from "../catalog/productQuery";

export const ADMIN_CUSTOMERS_PER_PAGE = 10;
export const MAXIMUM_CUSTOMER_PAGE = 1_000_000;

export interface UserRoleOption {
  value: UserRole;
  label: string;
}

export const userRoleOptions: readonly UserRoleOption[] = [
  { value: "customer", label: "Customer" },
  { value: "admin", label: "Administrator" },
];

export interface AccountStatusOption {
  value: "true" | "false";
  label: string;
}

export const accountStatusOptions: readonly AccountStatusOption[] = [
  { value: "true", label: "Active" },
  { value: "false", label: "Inactive" },
];

export interface AdminCustomerSortOption {
  value: string;
  label: string;
  sortBy: UserSortField;
  sortOrder: SortOrder;
}

export const adminCustomerSortOptions: readonly AdminCustomerSortOption[] = [
  { value: "created_at:desc", label: "Newest first", sortBy: "created_at", sortOrder: "desc" },
  { value: "created_at:asc", label: "Oldest first", sortBy: "created_at", sortOrder: "asc" },
  {
    value: "updated_at:desc",
    label: "Recently updated",
    sortBy: "updated_at",
    sortOrder: "desc",
  },
  {
    value: "updated_at:asc",
    label: "Least recently updated",
    sortBy: "updated_at",
    sortOrder: "asc",
  },
  { value: "email:asc", label: "Email: A to Z", sortBy: "email", sortOrder: "asc" },
  { value: "email:desc", label: "Email: Z to A", sortBy: "email", sortOrder: "desc" },
  { value: "full_name:asc", label: "Name: A to Z", sortBy: "full_name", sortOrder: "asc" },
  { value: "full_name:desc", label: "Name: Z to A", sortBy: "full_name", sortOrder: "desc" },
];

export interface AdminCustomerListParams {
  page: number;
  perPage: number;
  search: string | undefined;
  role: UserRole | undefined;
  isActive: boolean | undefined;
  sortBy: UserSortField;
  sortOrder: SortOrder;
}

const userSortFields: readonly UserSortField[] = [
  "created_at",
  "updated_at",
  "email",
  "full_name",
];

function parsePage(value: string | null): number {
  const parsed = parsePositiveInteger(value);
  if (parsed === undefined || parsed > MAXIMUM_CUSTOMER_PAGE) {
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

export function parseUserRole(value: string | null): UserRole | undefined {
  if (value === null) {
    return undefined;
  }
  return userRoleOptions.find((option) => option.value === value)?.value;
}

export function parseAccountStatus(value: string | null): boolean | undefined {
  if (value === "true") {
    return true;
  }
  if (value === "false") {
    return false;
  }
  return undefined;
}

function parseSortField(value: string | null): UserSortField {
  if (value !== null && userSortFields.includes(value as UserSortField)) {
    return value as UserSortField;
  }
  return "created_at";
}

function parseSortOrder(value: string | null): SortOrder {
  return value === "asc" ? "asc" : "desc";
}

export function customerSortOptionValue(sortBy: UserSortField, sortOrder: SortOrder): string {
  return `${sortBy}:${sortOrder}`;
}

export function parseAdminCustomerSortOption(value: string): {
  sortBy: UserSortField;
  sortOrder: SortOrder;
} {
  const option = adminCustomerSortOptions.find((candidate) => candidate.value === value);
  if (option === undefined) {
    return { sortBy: "created_at", sortOrder: "desc" };
  }
  return { sortBy: option.sortBy, sortOrder: option.sortOrder };
}

export function parseAdminCustomerSearchParams(
  searchParams: URLSearchParams,
): AdminCustomerListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ADMIN_CUSTOMERS_PER_PAGE,
    search: parseSearch(searchParams.get("search")),
    role: parseUserRole(searchParams.get("role")),
    isActive: parseAccountStatus(searchParams.get("is_active")),
    sortBy: parseSortField(searchParams.get("sort_by")),
    sortOrder: parseSortOrder(searchParams.get("sort_order")),
  };
}

export function buildAdminCustomerListQuery(
  params: AdminCustomerListParams,
): AdminUserListQuery {
  const query: AdminUserListQuery = {
    page: params.page,
    per_page: params.perPage,
    sort_by: params.sortBy,
    sort_order: params.sortOrder,
  };
  if (params.search !== undefined) {
    query.search = params.search;
  }
  if (params.role !== undefined) {
    query.role = params.role;
  }
  if (params.isActive !== undefined) {
    query.is_active = params.isActive;
  }
  return query;
}

export function hasActiveAdminCustomerFilters(params: AdminCustomerListParams): boolean {
  return (
    params.search !== undefined ||
    params.role !== undefined ||
    params.isActive !== undefined ||
    params.sortBy !== "created_at" ||
    params.sortOrder !== "desc"
  );
}
