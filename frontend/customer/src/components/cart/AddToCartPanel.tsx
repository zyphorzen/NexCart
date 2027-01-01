import { useState, type FormEvent } from "react";
import { Link, useLocation } from "react-router-dom";

import { ApiError } from "../../api/errors";
import { useAuth } from "../../auth/useAuth";
import { useCart } from "../../cart/useCart";
import { parsePositiveInteger } from "../../catalog/productQuery";

const maximumQuantity = 1_000_000;

interface AddToCartPanelProps {
  productId: number;
  productName: string;
}

export function AddToCartPanel({ productId, productName }: AddToCartPanelProps) {
  const { status } = useAuth();
  const { addItem } = useCart();
  const location = useLocation();
  const [quantityText, setQuantityText] = useState("1");
  const [pending, setPending] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const [addedQuantity, setAddedQuantity] = useState<number | null>(null);

  if (status === "initializing") {
    return (
      <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
        <p aria-live="polite" className="text-sm text-slate-600">
          Checking your account...
        </p>
      </div>
    );
  }

  if (status === "unauthenticated") {
    const returnPath = `${location.pathname}${location.search}`;
    return (
      <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
        <h2 className="text-sm font-semibold tracking-wide text-slate-900 uppercase">Purchase</h2>
        <p className="mt-3 text-sm leading-6 text-slate-600">Sign in to add this product to your cart.</p>
        <Link
          to="/login"
          state={{ from: returnPath }}
          className="mt-4 inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
        >
          Sign in to add to cart
        </Link>
      </div>
    );
  }

  const adjustQuantity = (delta: number): void => {
    const current = parsePositiveInteger(quantityText) ?? 1;
    const next = Math.min(maximumQuantity, Math.max(1, current + delta));
    setQuantityText(String(next));
    setError(null);
    setAddedQuantity(null);
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setError(null);
    setAddedQuantity(null);
    const quantity = parsePositiveInteger(quantityText);
    if (quantity === undefined || quantity > maximumQuantity) {
      setError("Enter a quantity between 1 and 1000000.");
      return;
    }

    setPending(true);
    try {
      await addItem(productId, quantity);
      setAddedQuantity(quantity);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        setError(caught.message);
      } else {
        setError("Unable to add this product to your cart.");
      }
    } finally {
      setPending(false);
    }
  };

  return (
    <div className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
      <h2 className="text-sm font-semibold tracking-wide text-slate-900 uppercase">Purchase</h2>
      <form
        onSubmit={(event) => {
          void handleSubmit(event);
        }}
        className="mt-4 space-y-4"
      >
        <div className="space-y-1.5">
          <label htmlFor="add-to-cart-quantity" className="block text-sm font-medium text-slate-800">
            Quantity
          </label>
          <div className="flex items-center gap-2">
            <button
              type="button"
              onClick={() => {
                adjustQuantity(-1);
              }}
              disabled={pending}
              aria-label="Decrease quantity"
              className="inline-flex size-10 items-center justify-center rounded-lg border border-slate-300 bg-white text-lg font-medium text-slate-700 transition-colors hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
            >
              &minus;
            </button>
            <input
              id="add-to-cart-quantity"
              type="number"
              min={1}
              max={maximumQuantity}
              inputMode="numeric"
              value={quantityText}
              onChange={(event) => {
                setQuantityText(event.target.value);
                setError(null);
                setAddedQuantity(null);
              }}
              disabled={pending}
              aria-invalid={error !== undefined}
              aria-describedby={error === undefined ? undefined : "add-to-cart-error"}
              className={`w-24 rounded-lg border px-3 py-2 text-center text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:bg-slate-100 ${
                error === undefined ? "border-slate-300 bg-white" : "border-rose-500 bg-rose-50/40"
              }`}
            />
            <button
              type="button"
              onClick={() => {
                adjustQuantity(1);
              }}
              disabled={pending}
              aria-label="Increase quantity"
              className="inline-flex size-10 items-center justify-center rounded-lg border border-slate-300 bg-white text-lg font-medium text-slate-700 transition-colors hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
            >
              +
            </button>
          </div>
        </div>

        <button
          type="submit"
          disabled={pending}
          className="inline-flex w-full items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500 sm:w-auto"
        >
          {pending ? "Adding..." : "Add to cart"}
        </button>
      </form>

      {error !== null && (
        <p id="add-to-cart-error" role="alert" className="mt-3 text-sm text-rose-700">
          {error}
        </p>
      )}

      {addedQuantity !== null && (
        <p role="status" className="mt-3 text-sm text-emerald-700">
          Added {addedQuantity} {productName} to your cart.{" "}
          <Link to="/cart" className="font-semibold text-brand-700 underline underline-offset-2">
            View cart
          </Link>
        </p>
      )}
    </div>
  );
}
