import { apiClient } from "./index";
import type { ApiResponse, Cart } from "./types";

export function fetchCart(signal?: AbortSignal): Promise<ApiResponse<Cart>> {
  return apiClient.get<Cart>("/cart", signal === undefined ? {} : { signal });
}

export function addCartItem(productId: number, quantity: number): Promise<ApiResponse<Cart>> {
  return apiClient.post<Cart>("/cart/items", { product_id: productId, quantity });
}

export function updateCartItem(itemId: number, quantity: number): Promise<ApiResponse<Cart>> {
  return apiClient.patch<Cart>(`/cart/items/${itemId}`, { quantity });
}

export function removeCartItem(itemId: number): Promise<ApiResponse<void>> {
  return apiClient.delete<void>(`/cart/items/${itemId}`);
}
