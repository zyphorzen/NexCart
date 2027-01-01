import { useCallback, useEffect, useState } from "react";

import { fetchCategories } from "../api/categories";
import { ApiError } from "../api/errors";
import type { Category } from "../api/types";

export type CategoriesState =
  | { status: "loading" }
  | { status: "success"; categories: Category[] }
  | { status: "error"; message: string };

interface StoredCategoriesState {
  requestKey: string;
  state: CategoriesState;
}

export interface CategoriesResult {
  state: CategoriesState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useCategories(perPage = 100): CategoriesResult {
  const requestKey = String(perPage);
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredCategoriesState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchCategories(
          { per_page: perPage, sort_by: "name", sort_order: "asc" },
          controller.signal,
        );
        if (!active) {
          return;
        }
        setStored({ requestKey, state: { status: "success", categories: response.data } });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load categories.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [perPage, requestKey, attempt]);

  const state: CategoriesState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const retry = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, retry };
}
