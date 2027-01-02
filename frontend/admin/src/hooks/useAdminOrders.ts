import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminOrders } from "../api/orders";
import type { Order, Pagination } from "../api/types";
import {
  buildAdminOrderListQuery,
  type AdminOrderListParams,
} from "../orders/orderQuery";

export type AdminOrderListState =
  | { status: "loading" }
  | { status: "success"; orders: Order[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredAdminOrderListState {
  requestKey: string;
  state: AdminOrderListState;
}

export interface AdminOrderListResult {
  state: AdminOrderListState;
  reload: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminOrders(params: AdminOrderListParams): AdminOrderListResult {
  const { page, perPage, status, userId, sortBy, sortOrder } = params;
  const requestKey = [
    page,
    perPage,
    status ?? "",
    userId ?? "",
    sortBy,
    sortOrder,
  ].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminOrderListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildAdminOrderListQuery({
      page,
      perPage,
      status,
      userId,
      sortBy,
      sortOrder,
    });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminOrders(query, controller.signal);
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            orders: response.data,
            pagination: response.meta?.pagination,
          },
        });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load orders.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [page, perPage, status, userId, sortBy, sortOrder, requestKey, attempt]);

  const state: AdminOrderListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, reload };
}
