import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchProducts } from "../api/products";
import type { Pagination, Product } from "../api/types";
import { buildProductListQuery, type ProductListParams } from "../catalog/productQuery";

export type ProductListState =
  | { status: "loading" }
  | { status: "success"; products: Product[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredProductListState {
  requestKey: string;
  state: ProductListState;
}

export interface ProductListResult {
  state: ProductListState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useProducts(params: ProductListParams): ProductListResult {
  const { page, perPage, search, categoryId, minPrice, maxPrice, sortBy, sortOrder } = params;
  const requestKey = [
    page,
    perPage,
    search ?? "",
    categoryId ?? "",
    minPrice ?? "",
    maxPrice ?? "",
    sortBy,
    sortOrder,
  ].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredProductListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildProductListQuery({
      page,
      perPage,
      search,
      categoryId,
      minPrice,
      maxPrice,
      sortBy,
      sortOrder,
    });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchProducts(query, controller.signal);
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
  }, [page, perPage, search, categoryId, minPrice, maxPrice, sortBy, sortOrder, requestKey, attempt]);

  const state: ProductListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const retry = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, retry };
}
