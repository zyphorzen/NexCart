import { useCallback, useEffect, useState } from "react";

import { ApiError } from "../api/errors";
import { fetchAllAdminProducts } from "../api/products";
import type { Product } from "../api/types";

export type AllProductsState =
  | { status: "loading" }
  | { status: "success"; products: Product[] }
  | { status: "error"; message: string };

interface StoredAllProductsState {
  attempt: number;
  state: AllProductsState;
}

export interface AllProductsResult {
  state: AllProductsState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAllAdminProducts(enabled = true): AllProductsResult {
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAllProductsState>({
    attempt: -1,
    state: { status: "loading" },
  });

  useEffect(() => {
    if (!enabled) {
      return;
    }
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const products = await fetchAllAdminProducts(controller.signal);
        if (!active) {
          return;
        }
        setStored({ attempt, state: { status: "success", products } });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message =
          error instanceof ApiError ? error.message : "Unable to load products.";
        setStored({ attempt, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [attempt, enabled]);

  const state: AllProductsState = !enabled
    ? { status: "success", products: [] }
    : stored.attempt === attempt
      ? stored.state
      : { status: "loading" };

  const retry = useCallback(() => {
    setAttempt((current) => current + 1);
  }, []);

  return { state, retry };
}
