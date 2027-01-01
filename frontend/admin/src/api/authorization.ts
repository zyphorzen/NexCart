import { apiClient } from "./index";
import type { AdminAccess, ApiResponse } from "./types";

export function fetchAdminAccess(signal?: AbortSignal): Promise<ApiResponse<AdminAccess>> {
  return apiClient.get<AdminAccess>("/admin/access", signal === undefined ? {} : { signal });
}
