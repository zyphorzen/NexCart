import { apiClient } from "./index";
import type { Address, ApiResponse, CreateAddressInput, UpdateAddressInput } from "./types";

export function fetchAddresses(signal?: AbortSignal): Promise<ApiResponse<Address[]>> {
  return apiClient.get<Address[]>("/users/me/addresses", signal === undefined ? {} : { signal });
}

export function createAddress(input: CreateAddressInput): Promise<ApiResponse<Address>> {
  return apiClient.post<Address>("/users/me/addresses", input);
}

export function updateAddress(
  addressId: number,
  input: UpdateAddressInput,
): Promise<ApiResponse<Address>> {
  return apiClient.patch<Address>(`/users/me/addresses/${addressId}`, input);
}

export function deleteAddress(addressId: number): Promise<ApiResponse<void>> {
  return apiClient.delete<void>(`/users/me/addresses/${addressId}`);
}
