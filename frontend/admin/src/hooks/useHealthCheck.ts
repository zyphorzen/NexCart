import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchHealth } from "../api/health";
import type { HealthStatus } from "../api/types";

export type HealthCheckState =
  | { status: "loading" }
  | { status: "success"; health: HealthStatus }
  | { status: "error"; message: string };

export interface HealthCheckResult {
  state: HealthCheckState;
  retry: () => void;
}

export function useHealthCheck(): HealthCheckResult {
  const [attempt, setAttempt] = useState(0);
  const [state, setState] = useState<HealthCheckState>({ status: "loading" });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchHealth(controller.signal);
        if (active) {
          setState({ status: "success", health: response.data });
        }
      } catch (error: unknown) {
        if (!active || (error instanceof Error && error.name === "AbortError")) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to reach the server.";
        setState({ status: "error", message });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [attempt]);

  const retry = useCallback(() => {
    setState({ status: "loading" });
    setAttempt((current) => current + 1);
  }, []);

  return { state, retry };
}
