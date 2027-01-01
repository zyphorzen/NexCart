import { apiClient } from "./index";
import type { ApiResponse, UpdateProfileInput, User } from "./types";

export function fetchProfile(signal?: AbortSignal): Promise<ApiResponse<User>> {
  return apiClient.get<User>("/users/me", signal === undefined ? {} : { signal });
}

export function updateProfile(input: UpdateProfileInput): Promise<ApiResponse<User>> {
  return apiClient.patch<User>("/users/me", input);
}
