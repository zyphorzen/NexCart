import { apiClient, type QueryValue } from "./index";
import type {
  AdminOrderListQuery,
  ApiResponse,
  Order,
  UpdateOrderStatusInput,
} from "./types";

function toQueryRecord(query: AdminOrderListQuery): Record<string, QueryValue> {
  const record: Record<string, QueryValue> = {};
  if (query.page !== undefined) {
    record.page = query.page;
  }
  if (query.per_page !== undefined) {
    record.per_page = query.per_page;
  }
  if (query.status !== undefined) {
    record.status = query.status;
  }
  if (query.user_id !== undefined) {
    record.user_id = query.user_id;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function fetchAdminOrders(
  query: AdminOrderListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Order[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Order[]>("/admin/orders", options);
}

export function fetchAdminOrder(
  orderId: number,
  signal?: AbortSignal,
): Promise<ApiResponse<Order>> {
  return apiClient.get<Order>(
    "/admin/orders/" + String(orderId),
    signal === undefined ? {} : { signal },
  );
}

export function updateAdminOrderStatus(
  orderId: number,
  input: UpdateOrderStatusInput,
): Promise<ApiResponse<Order>> {
  return apiClient.patch<Order>("/admin/orders/" + String(orderId) + "/status", input);
}
