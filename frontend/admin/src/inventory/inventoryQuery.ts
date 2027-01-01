import type {
  AdminInventoryListQuery,
  InventoryAdjustmentListQuery,
  InventorySortField,
  SortOrder,
} from "../api/types";
import { parsePositiveInteger } from "../catalog/productQuery";

export const ADMIN_INVENTORY_PER_PAGE = 10;
export const ADMIN_INVENTORY_ADJUSTMENTS_PER_PAGE = 10;
export const MAXIMUM_INVENTORY_PAGE = 1_000_000;

export interface AdminInventoryListParams {
  page: number;
  perPage: number;
  productId: number | undefined;
  lowStock: boolean | undefined;
  sortBy: InventorySortField;
  sortOrder: SortOrder;
}

export interface InventoryAdjustmentListParams {
  page: number;
  perPage: number;
}

export interface InventorySortOption {
  value: string;
  label: string;
  sortBy: InventorySortField;
  sortOrder: SortOrder;
}

export const adminInventorySortOptions: readonly InventorySortOption[] = [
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
    value: "quantity_available:asc",
    label: "Available: low to high",
    sortBy: "quantity_available",
    sortOrder: "asc",
  },
  {
    value: "quantity_available:desc",
    label: "Available: high to low",
    sortBy: "quantity_available",
    sortOrder: "desc",
  },
  {
    value: "quantity_on_hand:asc",
    label: "On hand: low to high",
    sortBy: "quantity_on_hand",
    sortOrder: "asc",
  },
  {
    value: "quantity_on_hand:desc",
    label: "On hand: high to low",
    sortBy: "quantity_on_hand",
    sortOrder: "desc",
  },
  {
    value: "product_id:asc",
    label: "Product ID: low to high",
    sortBy: "product_id",
    sortOrder: "asc",
  },
  {
    value: "product_id:desc",
    label: "Product ID: high to low",
    sortBy: "product_id",
    sortOrder: "desc",
  },
];

const inventorySortFields: readonly InventorySortField[] = [
  "product_id",
  "quantity_on_hand",
  "quantity_available",
  "updated_at",
];

function parsePage(value: string | null): number {
  const parsed = parsePositiveInteger(value);
  if (parsed === undefined || parsed > MAXIMUM_INVENTORY_PAGE) {
    return 1;
  }
  return parsed;
}

function parseLowStock(value: string | null): boolean | undefined {
  if (value === "true") {
    return true;
  }
  if (value === "false") {
    return false;
  }
  return undefined;
}

function parseSortField(value: string | null): InventorySortField {
  if (value !== null && inventorySortFields.includes(value as InventorySortField)) {
    return value as InventorySortField;
  }
  return "updated_at";
}

function parseSortOrder(value: string | null): SortOrder {
  return value === "asc" ? "asc" : "desc";
}

export function inventorySortOptionValue(
  sortBy: InventorySortField,
  sortOrder: SortOrder,
): string {
  return `${sortBy}:${sortOrder}`;
}

export function parseInventorySortOption(value: string): {
  sortBy: InventorySortField;
  sortOrder: SortOrder;
} {
  const option = adminInventorySortOptions.find((candidate) => candidate.value === value);
  if (option === undefined) {
    return { sortBy: "updated_at", sortOrder: "desc" };
  }
  return { sortBy: option.sortBy, sortOrder: option.sortOrder };
}

export function parseAdminInventorySearchParams(
  searchParams: URLSearchParams,
): AdminInventoryListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ADMIN_INVENTORY_PER_PAGE,
    productId: parsePositiveInteger(searchParams.get("product_id")),
    lowStock: parseLowStock(searchParams.get("low_stock")),
    sortBy: parseSortField(searchParams.get("sort_by")),
    sortOrder: parseSortOrder(searchParams.get("sort_order")),
  };
}

export function buildAdminInventoryListQuery(
  params: AdminInventoryListParams,
): AdminInventoryListQuery {
  const query: AdminInventoryListQuery = {
    page: params.page,
    per_page: params.perPage,
    sort_by: params.sortBy,
    sort_order: params.sortOrder,
  };
  if (params.productId !== undefined) {
    query.product_id = params.productId;
  }
  if (params.lowStock !== undefined) {
    query.low_stock = params.lowStock;
  }
  return query;
}

export function hasActiveAdminInventoryFilters(params: AdminInventoryListParams): boolean {
  return (
    params.productId !== undefined ||
    params.lowStock !== undefined ||
    params.sortBy !== "updated_at" ||
    params.sortOrder !== "desc"
  );
}

export function parseInventoryAdjustmentSearchParams(
  searchParams: URLSearchParams,
): InventoryAdjustmentListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: ADMIN_INVENTORY_ADJUSTMENTS_PER_PAGE,
  };
}

export function buildInventoryAdjustmentListQuery(
  params: InventoryAdjustmentListParams,
): InventoryAdjustmentListQuery {
  return {
    page: params.page,
    per_page: params.perPage,
  };
}
