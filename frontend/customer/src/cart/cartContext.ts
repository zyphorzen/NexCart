import { createContext } from "react";

import type { Cart } from "../api/types";

export type CartState =
  | { status: "idle" }
  | { status: "loading" }
  | { status: "ready"; cart: Cart }
  | { status: "error"; message: string };

export interface CartContextValue {
  state: CartState;
  reload: () => void;
  addItem: (productId: number, quantity: number) => Promise<Cart>;
  updateItem: (itemId: number, quantity: number) => Promise<Cart>;
  removeItem: (itemId: number) => Promise<Cart>;
}

export const CartContext = createContext<CartContextValue | null>(null);
