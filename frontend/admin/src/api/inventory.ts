import { apiClient, type QueryValue } from "./index";
import type {
  AdminInventoryListQuery,
  ApiResponse,
  CreateInventoryAdjustmentInput,
  InventoryAdjustment,
  InventoryAdjustmentListQuery,
  InventoryItem,
  UpdateInventoryInput,
} from "./types";

function toQueryRecord(query: AdminInventoryListQuery): Record<string, QueryValue> {
  const record: Record<string, QueryValue> = {};
  if (query.page !== undefined) {
    record.page = query.page;
  }
  if (query.per_page !== undefined) {
    record.per_page = query.per_page;
  }
  if (query.product_id !== undefined) {
    record.product_id = query.product_id;
  }
  if (query.low_stock !== undefined) {
    record.low_stock = query.low_stock;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

function toAdjustmentQueryRecord(
  query: InventoryAdjustmentListQuery,
): Record<string, QueryValue> {
  const record: Record<string, QueryValue> = {};
  if (query.page !== undefined) {
    record.page = query.page;
  }
  if (query.per_page !== undefined) {
    record.per_page = query.per_page;
  }
  return record;
}

export function fetchAdminInventory(
  query: AdminInventoryListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<InventoryItem[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<InventoryItem[]>("/admin/inventory", options);
}

export function fetchAdminInventoryItem(
  productId: number,
  signal?: AbortSignal,
): Promise<ApiResponse<InventoryItem>> {
  return apiClient.get<InventoryItem>(
    "/admin/inventory/" + String(productId),
    signal === undefined ? {} : { signal },
  );
}

export function updateAdminInventory(
  productId: number,
  input: UpdateInventoryInput,
): Promise<ApiResponse<InventoryItem>> {
  return apiClient.patch<InventoryItem>("/admin/inventory/" + String(productId), input);
}

export function fetchAdminInventoryAdjustments(
  productId: number,
  query: InventoryAdjustmentListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<InventoryAdjustment[]>> {
  const options = {
    query: toAdjustmentQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<InventoryAdjustment[]>(
    "/admin/inventory/" + String(productId) + "/adjustments",
    options,
  );
}

export function createAdminInventoryAdjustment(
  productId: number,
  input: CreateInventoryAdjustmentInput,
): Promise<ApiResponse<InventoryAdjustment>> {
  return apiClient.post<InventoryAdjustment>(
    "/admin/inventory/" + String(productId) + "/adjustments",
    input,
  );
}
