import { useState } from "react";
import { Link } from "react-router-dom";

import { ApiError } from "../../api/errors";
import type { CartItem } from "../../api/types";
import { useCart } from "../../cart/useCart";
import { formatPrice } from "../../catalog/format";
import { parsePositiveInteger } from "../../catalog/productQuery";

const maximumQuantity = 1_000_000;

interface CartItemRowProps {
  item: CartItem;
}

export function CartItemRow({ item }: CartItemRowProps) {
  const { updateItem, removeItem } = useCart();
  const [draft, setDraft] = useState<string | null>(null);
  const [pending, setPending] = useState<"update" | "remove" | null>(null);
  const [error, setError] = useState<string | null>(null);
  const quantityText = draft ?? String(item.quantity);

  const commitQuantity = async (nextQuantity: number): Promise<void> => {
    if (nextQuantity === item.quantity) {
      setDraft(null);
      return;
    }
    if (nextQuantity < 1 || nextQuantity > maximumQuantity) {
      setError("Enter a quantity between 1 and 1000000.");
      setDraft(null);
      return;
    }

    setError(null);
    setDraft(null);
    setPending("update");
    try {
      await updateItem(item.id, nextQuantity);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        setError(caught.message);
      } else {
        setError("Unable to update this item.");
      }
    } finally {
      setPending(null);
    }
  };

  const handleQuantityBlur = (): void => {
    const parsed = parsePositiveInteger(draft ?? String(item.quantity));
    if (parsed === undefined) {
      setError("Enter a quantity between 1 and 1000000.");
      setDraft(null);
      return;
    }
    void commitQuantity(parsed);
  };

  const handleRemove = async (): Promise<void> => {
    setError(null);
    setPending("remove");
    try {
      await removeItem(item.id);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        setError(caught.message);
      } else {
        setError("Unable to remove this item.");
      }
      setPending(null);
    }
  };

  const atMaximum = item.quantity >= maximumQuantity || item.quantity >= item.available_quantity;

  return (
    <article className="flex flex-col gap-4 rounded-2xl border border-slate-200 bg-white p-4 shadow-sm sm:flex-row sm:items-start sm:justify-between sm:p-5">
      <div className="min-w-0 space-y-1">
        <Link
          to={`/products/${item.product_id}`}
          className="text-base font-semibold text-slate-900 hover:text-brand-700"
        >
          {item.name}
        </Link>
        <p className="text-xs text-slate-500">SKU {item.sku}</p>
        <p className="text-sm text-slate-600">{formatPrice(item.price)} each</p>
        {!item.is_available && (
          <p className="text-xs font-medium text-rose-700">
            {item.available_quantity > 0
              ? `Only ${item.available_quantity} available. Reduce the quantity to continue.`
              : "This product is currently unavailable."}
          </p>
        )}
      </div>

      <div className="flex flex-col gap-3 sm:items-end">
        <p className="text-base font-semibold text-slate-900">{formatPrice(item.line_total)}</p>
        <div className="flex flex-wrap items-center gap-2">
          <div className="flex items-center gap-1">
            <button
              type="button"
              onClick={() => {
                void commitQuantity(item.quantity - 1);
              }}
              disabled={pending !== null || item.quantity <= 1}
              aria-label={`Decrease quantity for ${item.name}`}
              className="inline-flex size-9 items-center justify-center rounded-lg border border-slate-300 bg-white text-base font-medium text-slate-700 transition-colors hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
            >
              <span aria-hidden="true">&minus;</span>
            </button>
            <input
              type="number"
              min={1}
              max={maximumQuantity}
              inputMode="numeric"
              value={quantityText}
              onChange={(event) => {
                setDraft(event.target.value);
                setError(null);
              }}
              onBlur={handleQuantityBlur}
              onKeyDown={(event) => {
                if (event.key === "Enter") {
                  event.preventDefault();
                  event.currentTarget.blur();
                }
              }}
              disabled={pending !== null}
              aria-label={`Quantity for ${item.name}`}
              className="w-16 rounded-lg border border-slate-300 bg-white px-2 py-1.5 text-center text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:bg-slate-100"
            />
            <button
              type="button"
              onClick={() => {
                void commitQuantity(item.quantity + 1);
              }}
              disabled={pending !== null || atMaximum}
              aria-label={`Increase quantity for ${item.name}`}
              className="inline-flex size-9 items-center justify-center rounded-lg border border-slate-300 bg-white text-base font-medium text-slate-700 transition-colors hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
            >
              <span aria-hidden="true">+</span>
            </button>
          </div>
          <button
            type="button"
            onClick={() => {
              void handleRemove();
            }}
            disabled={pending !== null}
            aria-label={`Remove ${item.name} from cart`}
            className="rounded-lg border border-rose-200 bg-white px-3 py-2 text-sm font-medium text-rose-700 transition-colors hover:bg-rose-50 disabled:cursor-not-allowed disabled:opacity-50"
          >
            Remove
          </button>
        </div>
        {error !== null && (
          <p role="alert" className="text-sm text-rose-700">
            {error}
          </p>
        )}
      </div>
    </article>
  );
}
