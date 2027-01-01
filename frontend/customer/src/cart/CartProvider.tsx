import { useCallback, useEffect, useMemo, useState, type ReactNode } from "react";

import { addCartItem, fetchCart, removeCartItem, updateCartItem } from "../api/cart";
import { ApiError } from "../api/errors";
import type { Cart } from "../api/types";
import { useAuth } from "../auth/useAuth";
import { CartContext, type CartContextValue, type CartState } from "./cartContext";

interface CartProviderProps {
  children: ReactNode;
}

interface StoredCartState {
  requestKey: string;
  state: CartState;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function CartProvider({ children }: CartProviderProps) {
  const { status } = useAuth();
  const [attempt, setAttempt] = useState(0);
  const requestKey = status === "authenticated" ? `auth:${attempt}` : "idle";
  const [stored, setStored] = useState<StoredCartState>({
    requestKey: "",
    state: { status: "idle" },
  });

  useEffect(() => {
    if (status !== "authenticated") {
      return;
    }

    const controller = new AbortController();
    let active = true;

    const load = async (): Promise<void> => {
      try {
        const response = await fetchCart(controller.signal);
        if (active) {
          setStored({ requestKey, state: { status: "ready", cart: response.data } });
        }
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        const message = error instanceof ApiError ? error.message : "Unable to load your cart.";
        setStored({ requestKey, state: { status: "error", message } });
      }
    };

    void load();
    return () => {
      active = false;
      controller.abort();
    };
  }, [status, requestKey]);

  const reload = useCallback(() => {
    setAttempt((current) => current + 1);
  }, []);

  const addItem = useCallback(
    async (productId: number, quantity: number): Promise<Cart> => {
      const response = await addCartItem(productId, quantity);
      setStored({ requestKey, state: { status: "ready", cart: response.data } });
      return response.data;
    },
    [requestKey],
  );

  const updateItem = useCallback(
    async (itemId: number, quantity: number): Promise<Cart> => {
      const response = await updateCartItem(itemId, quantity);
      setStored({ requestKey, state: { status: "ready", cart: response.data } });
      return response.data;
    },
    [requestKey],
  );

  const removeItem = useCallback(
    async (itemId: number): Promise<Cart> => {
      await removeCartItem(itemId);
      const response = await fetchCart();
      setStored({ requestKey, state: { status: "ready", cart: response.data } });
      return response.data;
    },
    [requestKey],
  );

  const value = useMemo<CartContextValue>(() => {
    const state: CartState =
      status !== "authenticated"
        ? { status: "idle" }
        : stored.requestKey === requestKey
          ? stored.state
          : { status: "loading" };
    return {
      state,
      reload,
      addItem,
      updateItem,
      removeItem,
    };
  }, [status, stored, requestKey, reload, addItem, updateItem, removeItem]);

  return <CartContext.Provider value={value}>{children}</CartContext.Provider>;
}
