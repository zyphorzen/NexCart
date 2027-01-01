import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAdminProduct } from "../api/products";
import type { Product } from "../api/types";

export type AdminProductDetailState =
  | { status: "loading" }
  | { status: "success"; product: Product }
  | { status: "not_found" }
  | { status: "error"; message: string };

interface StoredAdminProductDetailState {
  requestKey: string;
  state: AdminProductDetailState;
}

export interface AdminProductDetailResult {
  state: AdminProductDetailState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminProduct(productId: number | null): AdminProductDetailResult {
  const requestKey = productId === null ? "invalid" : String(productId);
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminProductDetailState>({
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
        const response = await fetchAdminProduct(productId, controller.signal);
        if (!active) {
          return;
        }
        setStored({ requestKey, state: { status: "success", product: response.data } });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        if (error instanceof ApiError && error.code === "not_found") {
          setStored({ requestKey, state: { status: "not_found" } });
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load this product.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [productId, requestKey, attempt]);

  const state: AdminProductDetailState =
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
