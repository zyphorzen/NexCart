import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminPayments } from "../api/payments";
import type { Pagination, Payment } from "../api/types";
import {
  buildOrderPaymentListQuery,
  type OrderPaymentListParams,
} from "../orders/orderQuery";

export type OrderPaymentListState =
  | { status: "loading" }
  | { status: "success"; payments: Payment[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredOrderPaymentListState {
  requestKey: string;
  state: OrderPaymentListState;
}

export interface OrderPaymentListResult {
  state: OrderPaymentListState;
  reload: () => void;
  replacePayment: (payment: Payment) => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useOrderPayments(
  orderId: number | null,
  params: OrderPaymentListParams,
): OrderPaymentListResult {
  const { page, perPage } = params;
  const requestKey = orderId === null ? "disabled" : [orderId, page, perPage].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredOrderPaymentListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    if (orderId === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;
    const query = buildOrderPaymentListQuery(orderId, { page, perPage });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminPayments(query, controller.signal);
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            payments: response.data,
            pagination: response.meta?.pagination,
          },
        });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load order payments.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [orderId, page, perPage, requestKey, attempt]);

  const state: OrderPaymentListState =
    orderId === null
      ? { status: "success", payments: [], pagination: undefined }
      : stored.requestKey === requestKey
        ? stored.state
        : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  const replacePayment = useCallback(
    (payment: Payment) => {
      if (orderId === null) {
        return;
      }
      setStored((current) => {
        if (current.requestKey !== requestKey || current.state.status !== "success") {
          return current;
        }
        return {
          requestKey,
          state: {
            ...current.state,
            payments: current.state.payments.map((item) =>
              item.id === payment.id ? payment : item,
            ),
          },
        };
      });
    },
    [orderId, requestKey],
  );

  return { state, reload, replacePayment };
}
