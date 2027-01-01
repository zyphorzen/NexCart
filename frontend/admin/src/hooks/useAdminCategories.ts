import { useCallback, useEffect, useState } from "react";

import { fetchAdminCategories } from "../api/categories";
import { ApiError } from "../api/errors";
import type { Category, Pagination } from "../api/types";
import {
  buildAdminCategoryListQuery,
  type AdminCategoryListParams,
} from "../catalog/categoryQuery";

export type AdminCategoryListState =
  | { status: "loading" }
  | { status: "success"; categories: Category[]; pagination: Pagination | undefined }
  | { status: "error"; message: string };

interface StoredAdminCategoryListState {
  requestKey: string;
  state: AdminCategoryListState;
}

export interface AdminCategoryListResult {
  state: AdminCategoryListState;
  reload: () => void;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAdminCategoryList(params: AdminCategoryListParams): AdminCategoryListResult {
  const { page, perPage, search, isActive, sortBy, sortOrder } = params;
  const requestKey = [
    page,
    perPage,
    search ?? "",
    isActive === undefined ? "" : String(isActive),
    sortBy,
    sortOrder,
  ].join("|");
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAdminCategoryListState>({
    requestKey: "",
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;
    const query = buildAdminCategoryListQuery({
      page,
      perPage,
      search,
      isActive,
      sortBy,
      sortOrder,
    });

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAdminCategories(query, controller.signal);
        if (!active) {
          return;
        }
        setStored({
          requestKey,
          state: {
            status: "success",
            categories: response.data,
            pagination: response.meta?.pagination,
          },
        });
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
  }, [page, perPage, search, isActive, sortBy, sortOrder, requestKey, attempt]);

  const state: AdminCategoryListState =
    stored.requestKey === requestKey ? stored.state : { status: "loading" };

  const reload = useCallback(() => {
    setStored({ requestKey, state: { status: "loading" } });
    setAttempt((current) => current + 1);
  }, [requestKey]);

  return { state, reload };
}
