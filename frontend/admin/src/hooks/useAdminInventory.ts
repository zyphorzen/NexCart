import { useCallback, useEffect, useState } from "react";

import { fetchAdminInventory } from "../api/inventory";
import { ApiError } from "../api/errors";
import type { InventoryItem, Pagination } from "../api/types";
import {
  buildAdminInventoryListQuery,
  type AdminInventoryListParams,
} from "../inventory/inventoryQuery";

export type AdminInventoryListState =
  | { status: "loading" }
  | { status: "success"; items: InventoryItem[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredAdminInventoryListState {
  requestKey: string;
  state: AdminInventoryListState;
}

export interface AdminInventoryListResult {
  state: AdminInventoryListState;
  reload: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminInventory(params: AdminInventoryListParams): AdminInventoryListResult {
  const { page, perPage, productId, lowStock, sortBy, sortOrder } = params;
  const requestKey = [
    page,
    perPage,
    productId ?? "",
    lowStock === undefined ? "" : String(lowStock),
    sortBy,
    sortOrder,
  ].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminInventoryListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildAdminInventoryListQuery({
      page,
      perPage,
      productId,
      lowStock,
      sortBy,
      sortOrder,
    });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminInventory(query, controller.signal);
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            items: response.data,
            pagination: response.meta?.pagination,
          },
        });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load inventory.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [page, perPage, productId, lowStock, sortBy, sortOrder, requestKey, attempt]);

  const state: AdminInventoryListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, reload };
}
