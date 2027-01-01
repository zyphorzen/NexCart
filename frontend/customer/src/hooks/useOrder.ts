import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchOrder } from "../api/orders";
import type { Order } from "../api/types";

export type OrderState =
  | { status: "loading" }
  | { status: "success"; order: Order }
  | { status: "not_found" }
  | { status: "error"; message: string };

interface StoredOrderState {
  requestKey: string;
  state: OrderState;
}

export interface OrderResult {
  state: OrderState;
  retry: () => void;
  replaceOrder: (order: Order) => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useOrder(orderId: number | null): OrderResult {
  const requestKey = orderId === null ? "invalid" : String(orderId);
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredOrderState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    if (orderId === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchOrder(orderId, controller.signal);
        if (active) {
          setStored({ requestKey, state: { status: "success", order: response.data } });
        }
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        if (error instanceof ApiError && error.code === "not_found") {
          setStored({ requestKey, state: { status: "not_found" } });
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load this order.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [orderId, requestKey, attempt]);

  const state: OrderState =
    orderId === null
      ? { status: "not_found" }
      : stored.requestKey === requestKey
        ? stored.state
        : { status: "loading" };

  const retry = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  const replaceOrder = useCallback(
    (order: Order) => {
      if (orderId === null) {
        return;
      }
      setStored({ requestKey, state: { status: "success", order } });
    },
    [orderId, requestKey],
  );

  return { state, retry, replaceOrder };
}
