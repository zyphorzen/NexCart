import { useCallback, useEffect, useState } from "react";

import { buildOrderListQuery, type OrderListParams } from "../account/orderQuery";
import { ApiError } from "../api/errors";
import { fetchOrders } from "../api/orders";
import type { Order, Pagination } from "../api/types";

export type OrderListState =
  | { status: "loading" }
  | { status: "success"; orders: Order[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredOrderListState {
  requestKey: string;
  state: OrderListState;
}

export interface OrderListResult {
  state: OrderListState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useOrders(params: OrderListParams): OrderListResult {
  const { page, perPage, status, sortBy, sortOrder } = params;
  const requestKey = [page, perPage, status ?? "", sortBy, sortOrder].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredOrderListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildOrderListQuery({ page, perPage, status, sortBy, sortOrder });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchOrders(query, controller.signal);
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
        const message = error instanceof ApiError ? error.message : "Unable to load your orders.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [page, perPage, status, sortBy, sortOrder, requestKey, attempt]);

  const state: OrderListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const retry = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, retry };
}
