import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminUser } from "../api/users";
import type { User } from "../api/types";

export type AdminCustomerDetailState =
  | { status: "loading" }
  | { status: "success"; customer: User }
  | { status: "not_found" }
  | { status: "error"; message: string };

interface StoredAdminCustomerDetailState {
  requestKey: string;
  state: AdminCustomerDetailState;
}

export interface AdminCustomerDetailResult {
  state: AdminCustomerDetailState;
  retry: () => void;
  replaceCustomer: (customer: User) => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminCustomer(userId: number | null): AdminCustomerDetailResult {
  const requestKey = userId === null ? "invalid" : String(userId);
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminCustomerDetailState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    if (userId === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminUser(userId, controller.signal);
        if (!active) {
          return;
        }
        setStored({ requestKey, state: { status: "success", customer: response.data } });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        if (error instanceof ApiError && error.code === "not_found") {
          setStored({ requestKey, state: { status: "not_found" } });
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load this customer.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [userId, requestKey, attempt]);

  const state: AdminCustomerDetailState =
    userId === null
      ? { status: "not_found" }
      : stored.requestKey === requestKey
        ? stored.state
        : { status: "loading" };

  const retry = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  const replaceCustomer = useCallback(
    (customer: User) => {
      if (userId === null) {
        return;
      }
      setStored({ requestKey, state: { status: "success", customer } });
    },
    [userId, requestKey],
  );

  return { state, retry, replaceCustomer };
}
