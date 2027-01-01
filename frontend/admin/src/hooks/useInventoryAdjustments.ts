import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminInventoryAdjustments } from "../api/inventory";
import type { InventoryAdjustment, Pagination } from "../api/types";
import {
  buildInventoryAdjustmentListQuery,
  type InventoryAdjustmentListParams,
} from "../inventory/inventoryQuery";

export type InventoryAdjustmentListState =
  | { status: "loading" }
  | {
      status: "success";
      adjustments: InventoryAdjustment[];
      pagination: Pagination | undefined;
    }
  | { status: "error"; message: string };

interface StoredInventoryAdjustmentListState {
  requestKey: string;
  state: InventoryAdjustmentListState;
}

export interface InventoryAdjustmentListResult {
  state: InventoryAdjustmentListState;
  reload: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useInventoryAdjustments(
  productId: number | null,
  params: InventoryAdjustmentListParams,
): InventoryAdjustmentListResult {
  const { page, perPage } = params;
  const requestKey =
    productId === null ? "invalid" : [productId, page, perPage].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredInventoryAdjustmentListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    if (productId === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;
    const query = buildInventoryAdjustmentListQuery({ page, perPage });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminInventoryAdjustments(
          productId,
          query,
          controller.signal,
        );
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            adjustments: response.data,
            pagination: response.meta?.pagination,
          },
        });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load stock history.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [productId, page, perPage, requestKey, attempt]);

  const state: InventoryAdjustmentListState =
    productId === null
      ? { status: "success", adjustments: [], pagination: undefined }
      : stored.requestKey === requestKey
        ? stored.state
        : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, reload };
}
