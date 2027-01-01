import type { OrderListQuery, OrderSortField, OrderStatus, SortOrder } from "../api/types";

export const ORDERS_PER_PAGE = 10;
export const MAXIMUM_ORDER_PAGE = 1_000_000;

export interface OrderStatusOption {
  value: OrderStatus;
  label: string;
}

export const orderStatusOptions: readonly OrderStatusOption[] = [
  { value: "pending", label: "Pending" },
  { value: "confirmed", label: "Confirmed" },
  { value: "processing", label: "Processing" },
  { value: "shipped", label: "Shipped" },
  { value: "delivered", label: "Delivered" },
  { value: "cancelled", label: "Cancelled" },
];

export interface OrderSortOption {
  value: string;
  label: string;
  sortBy: OrderSortField;
  sortOrder: SortOrder;
}

export const orderSortOptions: readonly OrderSortOption[] = [
  { value: "created_at:desc", label: "Newest first", sortBy: "created_at", sortOrder: "desc" },
  { value: "created_at:asc", label: "Oldest first", sortBy: "created_at", sortOrder: "asc" },
  { value: "total_amount:desc", label: "Total: high to low", sortBy: "total_amount", sortOrder: "desc" },
  { value: "total_amount:asc", label: "Total: low to high", sortBy: "total_amount", sortOrder: "asc" },
];

export interface OrderListParams {
  page: number;
  perPage: number;
  status: OrderStatus | undefined;
  sortBy: OrderSortField;
  sortOrder: SortOrder;
}

const positiveIntegerPattern = /^[1-9][0-9]*$/u;
const orderSortFields: readonly OrderSortField[] = ["created_at", "updated_at", "total_amount"];

function parsePositiveInteger(value: string | null): number | undefined {
  if (value === null) {
    return undefined;
  }
  const trimmed = value.trim();
  if (!positiveIntegerPattern.test(trimmed)) {
    return undefined;
  }
  const parsed = Number(trimmed);
  return Number.isSafeInteger(parsed) ? parsed : undefined;
}

function parsePage(value: string | null): number {
  const parsed = parsePositiveInteger(value);
  if (parsed === undefined || parsed > MAXIMUM_ORDER_PAGE) {
    return 1;
  }
  return parsed;
}

export function parseOrderStatus(value: string | null): OrderStatus | undefined {
  if (value === null) {
    return undefined;
  }
  return orderStatusOptions.find((option) => option.value === value)?.value;
}

function parseSortField(value: string | null): OrderSortField {
  if (value !== null && orderSortFields.includes(value as OrderSortField)) {
    return value as OrderSortField;
  }
  return "created_at";
}

function parseSortOrder(value: string | null): SortOrder {
  return value === "asc" ? "asc" : "desc";
}

export function sortOptionValue(sortBy: OrderSortField, sortOrder: SortOrder): string {
  return `${sortBy}:${sortOrder}`;
}

export function parseSortOption(value: string): { sortBy: OrderSortField; sortOrder: SortOrder } {
  const option = orderSortOptions.find((candidate) => candidate.value === value);
  if (option === undefined) {
    return { sortBy: "created_at", sortOrder: "desc" };
  }
  return { sortBy: option.sortBy, sortOrder: option.sortOrder };
}

export function parseOrderSearchParams(searchParams: URLSearchParams): OrderListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ORDERS_PER_PAGE,
    status: parseOrderStatus(searchParams.get("status")),
    sortBy: parseSortField(searchParams.get("sort_by")),
    sortOrder: parseSortOrder(searchParams.get("sort_order")),
  };
}

export function buildOrderListQuery(params: OrderListParams): OrderListQuery {
  const query: OrderListQuery = {
    page: params.page,
    per_page: params.perPage,
    sort_by: params.sortBy,
    sort_order: params.sortOrder,
  };
  if (params.status !== undefined) {
    query.status = params.status;
  }
  return query;
}

export function hasActiveOrderFilters(params: OrderListParams): boolean {
  return params.status !== undefined || params.sortBy !== "created_at" || params.sortOrder !== "desc";
}

export function formatOrderCount(count: number): string {
  return `${count} ${count === 1 ? "order" : "orders"}`;
}
