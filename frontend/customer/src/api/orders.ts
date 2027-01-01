import { apiClient, type QueryValue } from "./index";
import type { ApiResponse, Order, OrderListQuery } from "./types";

function toQueryRecord(query: OrderListQuery): Record<string, QueryValue> {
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
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function createOrder(addressId: number): Promise<ApiResponse<Order>> {
  return apiClient.post<Order>("/orders", { address_id: addressId });
}

export function fetchOrders(
  query: OrderListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Order[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Order[]>("/orders", options);
}

export function fetchOrder(orderId: number, signal?: AbortSignal): Promise<ApiResponse<Order>> {
  return apiClient.get<Order>(`/orders/${orderId}`, signal === undefined ? {} : { signal });
}

export function cancelOrder(orderId: number): Promise<ApiResponse<Order>> {
  return apiClient.post<Order>(`/orders/${orderId}/cancel`);
}
