import { useCallback, useEffect, useState } from "react";

import { createAddress, fetchAddresses } from "../api/addresses";
import { ApiError } from "../api/errors";
import type { Address, CreateAddressInput } from "../api/types";

export type AddressesState =
  | { status: "loading" }
  | { status: "success"; addresses: Address[] }
  | { status: "error"; message: string };

interface StoredAddressesState {
  attempt: number;
  state: AddressesState;
}

export interface AddressesResult {
  state: AddressesState;
  retry: () => void;
  addAddress: (input: CreateAddressInput) => Promise<Address>;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function useAddresses(): AddressesResult {
  const [attempt, setAttempt] = useState(0);
  const [stored, setStored] = useState<StoredAddressesState>({
    attempt: -1,
    state: { status: "loading" },
  });

  useEffect(() => {
    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchAddresses(controller.signal);
        if (active) {
          setStored({ attempt, state: { status: "success", addresses: response.data } });
        }
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load your addresses.";
        setStored({ attempt, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [attempt]);

  const state: AddressesState = stored.attempt === attempt ? stored.state : { status: "loading" };

  const retry = useCallback(() => {
    setAttempt((current) => current + 1);
  }, []);

  const addAddress = useCallback(
    async (input: CreateAddressInput): Promise<Address> => {
      const response = await createAddress(input);
      setStored((current) => {
        const existing =
          current.attempt === attempt && current.state.status === "success"
            ? current.state.addresses
            : [];
        return {
          attempt,
          state: { status: "success", addresses: [...existing, response.data] },
        };
      });
      return response.data;
    },
    [attempt],
  );

  return { state, retry, addAddress };
}
