import { useCallback, useEffect, useState } from "react";

import { fetchAllAdminCategories } from "../api/categories";
import { ApiError } from "../api/errors";
import type { Category } from "../api/types";

export type AllCategoriesState =
  | { status: "loading" }
  | { status: "success"; categories: Category[] }
  | { status: "error"; message: string };

interface StoredAllCategoriesState {
  attempt: number;
  state: AllCategoriesState;
}

export interface AllCategoriesResult {
  state: AllCategoriesState;
  retry: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAllAdminCategories(): AllCategoriesResult {
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAllCategoriesState>({
    attempt: -1,
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const categories = await fetchAllAdminCategories(controller.signal);
        if (!active) {
          return;
        }
        setStored({ attempt, state: { status: "success", categories } });
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load categories.";
        setStored({ attempt, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [attempt]);

  const state: AllCategoriesState = stored.attempt === attempt ? stored.state : { status: "loading" };

  const retry = useCallback(() => {
    setAttempt((current) => current + 1);
  }, []);

  return { state, retry };
}
