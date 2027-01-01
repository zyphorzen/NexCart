import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminProducts } from "../api/products";
import type { Pagination, Product } from "../api/types";
import {
  buildAdminProductListQuery,
  type AdminProductListParams,
} from "../catalog/productQuery";

export type AdminProductListState =
  | { status: "loading" }
  | { status: "success"; products: Product[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredAdminProductListState {
  requestKey: string;
  state: AdminProductListState;
}

export interface AdminProductListResult {
  state: AdminProductListState;
  reload: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminProducts(params: AdminProductListParams): AdminProductListResult {
  const {
    page,
    perPage,
    search,
    categoryId,
    isActive,
    minPrice,
    maxPrice,
    sortBy,
    sortOrder,
  } = params;
  const requestKey = [
    page,
    perPage,
    search ?? "",
    categoryId ?? "",
    isActive === undefined ? "" : String(isActive),
    minPrice ?? "",
    maxPrice ?? "",
    sortBy,
    sortOrder,
  ].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminProductListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildAdminProductListQuery({
      page,
      perPage,
      search,
      categoryId,
      isActive,
      minPrice,
      maxPrice,
      sortBy,
      sortOrder,
    });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminProducts(query, controller.signal);
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            products: response.data,
            pagination: response.meta?.pagination,
          },
        });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load products.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [
    page,
    perPage,
    search,
    categoryId,
    isActive,
    minPrice,
    maxPrice,
    sortBy,
    sortOrder,
    requestKey,
    attempt,
  ]);

  const state: AdminProductListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, reload };
}
