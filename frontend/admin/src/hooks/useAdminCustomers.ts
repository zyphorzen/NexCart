import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminUsers } from "../api/users";
import type { Pagination, User } from "../api/types";
import {
  buildAdminCustomerListQuery,
  type AdminCustomerListParams,
} from "../customers/customerQuery";

export type AdminCustomerListState =
  | { status: "loading" }
  | { status: "success"; customers: User[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredAdminCustomerListState {
  requestKey: string;
  state: AdminCustomerListState;
}

export interface AdminCustomerListResult {
  state: AdminCustomerListState;
  reload: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminCustomers(params: AdminCustomerListParams): AdminCustomerListResult {
  const { page, perPage, search, role, isActive, sortBy, sortOrder } = params;
  const requestKey = [
    page,
    perPage,
    search ?? "",
    role ?? "",
    isActive === undefined ? "" : String(isActive),
    sortBy,
    sortOrder,
  ].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminCustomerListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildAdminCustomerListQuery({
      page,
      perPage,
      search,
      role,
      isActive,
      sortBy,
      sortOrder,
    });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminUsers(query, controller.signal);
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            customers: response.data,
            pagination: response.meta?.pagination,
          },
        });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load customers.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [page, perPage, search, role, isActive, sortBy, sortOrder, requestKey, attempt]);

  const state: AdminCustomerListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, reload };
}
