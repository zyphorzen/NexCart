import { apiClient } from "./index";
import type { ApiResponse, HealthStatus } from "./types";

export function fetchHealth(signal?: AbortSignal): Promise<ApiResponse<HealthStatus>> {
  const options = signal === undefined ? {} : { signal };
  return apiClient.get<HealthStatus>("/health", options);
}
