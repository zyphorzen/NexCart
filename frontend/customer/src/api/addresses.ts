import { apiClient } from "./index";
import type { Address, ApiResponse, CreateAddressInput } from "./types";

export function fetchAddresses(signal?: AbortSignal): Promise<ApiResponse<Address[]>> {
  return apiClient.get<Address[]>("/users/me/addresses", signal === undefined ? {} : { signal });
}

export function createAddress(input: CreateAddressInput): Promise<ApiResponse<Address>> {
  return apiClient.post<Address>("/users/me/addresses", input);
}
