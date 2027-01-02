import { useCallback, useEffect, useState } from "react";

import { fetchAnalyticsReport } from "../api/analytics";
import { ApiError } from "../api/errors";
import type { AnalyticsReport } from "../api/types";

export type AnalyticsReportState =
  | { status: "loading" }
  | { status: "success"; report: AnalyticsReport }
  | { status: "error"; message: string };

export interface AnalyticsReportResult {
  state: AnalyticsReportState;
  reload: () => void;
}

export function useAnalyticsReport(): AnalyticsReportResult {
  const [attempt, setAttempt] = useState(0);
  const [state, setState] = useState<AnalyticsReportState>({ status: "loading" });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAnalyticsReport(controller.signal);
        if (active) {
          setState({ status: "success", report: response.data });
        }
      } catch (error: unknown) {
        if (!active || (error instanceof Error && error.name === "AbortError")) {
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load analytics.";
        setState({ status: "error", message });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [attempt]);

  const reload = useCallback(() => {
    setState({ status: "loading" });
    setAttempt((current) => current + 1);
  }, []);

  return { state, reload };
}
