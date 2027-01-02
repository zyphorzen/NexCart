import type {
  AdminOrderListQuery,
  AdminPaymentListQuery,
  OrderSortField,
  OrderStatus,
  SortOrder,
} from "../api/types";
import { parsePositiveInteger } from "../catalog/productQuery";

export const ADMIN_ORDERS_PER_PAGE = 10;
export const ADMIN_ORDER_PAYMENTS_PER_PAGE = 10;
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

export interface AdminOrderSortOption {
  value: string;
  label: string;
  sortBy: OrderSortField;
  sortOrder: SortOrder;
}

export const adminOrderSortOptions: readonly AdminOrderSortOption[] = [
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
  {
    value: "total_amount:desc",
    label: "Total: high to low",
    sortBy: "total_amount",
    sortOrder: "desc",
  },
  {
    value: "total_amount:asc",
    label: "Total: low to high",
    sortBy: "total_amount",
    sortOrder: "asc",
  },
];

export interface AdminOrderListParams {
  page: number;
  perPage: number;
  status: OrderStatus | undefined;
  userId: number | undefined;
  sortBy: OrderSortField;
  sortOrder: SortOrder;
}

export interface OrderPaymentListParams {
  page: number;
  perPage: number;
}

const orderSortFields: readonly OrderSortField[] = [
  "created_at",
  "updated_at",
  "total_amount",
];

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

export function orderSortOptionValue(sortBy: OrderSortField, sortOrder: SortOrder): string {
  return `${sortBy}:${sortOrder}`;
}

export function parseAdminOrderSortOption(value: string): {
  sortBy: OrderSortField;
  sortOrder: SortOrder;
} {
  const option = adminOrderSortOptions.find((candidate) => candidate.value === value);
  if (option === undefined) {
    return { sortBy: "created_at", sortOrder: "desc" };
  }
  return { sortBy: option.sortBy, sortOrder: option.sortOrder };
}

export function parseAdminOrderSearchParams(
  searchParams: URLSearchParams,
): AdminOrderListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ADMIN_ORDERS_PER_PAGE,
    status: parseOrderStatus(searchParams.get("status")),
    userId: parsePositiveInteger(searchParams.get("user_id")),
    sortBy: parseSortField(searchParams.get("sort_by")),
    sortOrder: parseSortOrder(searchParams.get("sort_order")),
  };
}

export function buildAdminOrderListQuery(
  params: AdminOrderListParams,
): AdminOrderListQuery {
  const query: AdminOrderListQuery = {
    page: params.page,
    per_page: params.perPage,
    sort_by: params.sortBy,
    sort_order: params.sortOrder,
  };
  if (params.status !== undefined) {
    query.status = params.status;
  }
  if (params.userId !== undefined) {
    query.user_id = params.userId;
  }
  return query;
}

export function hasActiveAdminOrderFilters(params: AdminOrderListParams): boolean {
  return (
    params.status !== undefined ||
    params.userId !== undefined ||
    params.sortBy !== "created_at" ||
    params.sortOrder !== "desc"
  );
}

export function parseOrderPaymentSearchParams(
  searchParams: URLSearchParams,
): OrderPaymentListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ADMIN_ORDER_PAYMENTS_PER_PAGE,
  };
}

export function buildOrderPaymentListQuery(
  orderId: number,
  params: OrderPaymentListParams,
): AdminPaymentListQuery {
  return {
    page: params.page,
    per_page: params.perPage,
    order_id: orderId,
    sort_by: "created_at",
    sort_order: "desc",
  };
}
