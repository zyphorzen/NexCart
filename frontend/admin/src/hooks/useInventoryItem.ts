import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminInventoryItem } from "../api/inventory";
import type { InventoryItem } from "../api/types";

export type InventoryItemState =
  | { status: "loading" }
  | { status: "success"; item: InventoryItem }
  | { status: "not_found" }
  | { status: "error"; message: string };

interface StoredInventoryItemState {
  requestKey: string;
  state: InventoryItemState;
}

export interface InventoryItemResult {
  state: InventoryItemState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useInventoryItem(productId: number | null): InventoryItemResult {
  const requestKey = productId === null ? "invalid" : String(productId);
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredInventoryItemState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    if (productId === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminInventoryItem(productId, controller.signal);
        if (!active) {
          return;
        }
        setStored({ requestKey, state: { status: "success", item: response.data } });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        if (error instanceof ApiError && error.code === "not_found") {
          setStored({ requestKey, state: { status: "not_found" } });
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load this inventory item.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [productId, requestKey, attempt]);

  const state: InventoryItemState =
    productId === null
      ? { status: "not_found" }
      : stored.requestKey === requestKey
        ? stored.state
        : { status: "loading" };

  const retry = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, retry };
}
