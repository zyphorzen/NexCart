import { apiClient } from "./index";
import type { ApiResponse, Order } from "./types";

export function createOrder(addressId: number): Promise<ApiResponse<Order>> {
  return apiClient.post<Order>("/orders", { address_id: addressId });
}

export function fetchOrder(orderId: number, signal?: AbortSignal): Promise<ApiResponse<Order>> {
  return apiClient.get<Order>(`/orders/${orderId}`, signal === undefined ? {} : { signal });
}
