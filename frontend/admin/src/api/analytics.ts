import { apiClient } from "./index";
import type { AnalyticsReport, ApiResponse } from "./types";

export function fetchAnalyticsReport(signal?: AbortSignal): Promise<ApiResponse<AnalyticsReport>> {
  return apiClient.get<AnalyticsReport>(
    "/admin/analytics",
    signal === undefined ? {} : { signal },
  );
}
