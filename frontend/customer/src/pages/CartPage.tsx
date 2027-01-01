import { Link } from "react-router-dom";

import { useCart } from "../cart/useCart";
import { formatPrice } from "../catalog/format";
import { CartItemRow } from "../components/cart/CartItemRow";

export function CartPage() {
  const { state, reload } = useCart();

  return (
    <section className="space-y-8">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Shopping</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Your cart</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Review your items, adjust quantities, and continue to checkout when you are ready.
        </p>
      </header>

      {(state.status === "idle" || state.status === "loading") && (
        <div role="status" aria-live="polite" className="space-y-4">
          <p className="text-sm font-medium text-slate-600">Loading your cart...</p>
          {[0, 1].map((item) => (
            <div key={item} className="h-28 animate-pulse rounded-2xl border border-slate-200 bg-slate-100" />
          ))}
        </div>
      )}

      {state.status === "error" && (
        <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
          <p>{state.message}</p>
          <button
            type="button"
            onClick={reload}
            className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try again
          </button>
        </div>
      )}

      {state.status === "ready" && state.cart.items.length === 0 && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h2 className="text-lg font-semibold text-slate-900">Your cart is empty</h2>
          <p className="mt-2 text-sm text-slate-600">
            Browse the catalog and add products to start your order.
          </p>
          <Link
            to="/products"
            className="mt-5 inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Browse products
          </Link>
        </div>
      )}

      {state.status === "ready" && state.cart.items.length > 0 && (
        <div className="grid gap-8 lg:grid-cols-[minmax(0,1fr)_20rem] lg:items-start">
          <div className="space-y-4">
            {state.cart.items.map((item) => (
              <CartItemRow key={item.id} item={item} />
            ))}
          </div>

          <aside aria-labelledby="cart-summary-heading" className="lg:sticky lg:top-6">
            <div className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
              <h2 id="cart-summary-heading" className="text-base font-semibold text-slate-900">
                Order summary
              </h2>
              <dl className="space-y-2 text-sm">
                <div className="flex items-center justify-between gap-3 text-slate-600">
                  <dt>Total items</dt>
                  <dd className="font-medium text-slate-900">{state.cart.total_quantity}</dd>
                </div>
                <div className="flex items-center justify-between gap-3 border-t border-slate-200 pt-3 text-base">
                  <dt className="font-semibold text-slate-900">Subtotal</dt>
                  <dd className="font-semibold text-slate-900">{formatPrice(state.cart.subtotal)}</dd>
                </div>
              </dl>

              {state.cart.items.some((item) => !item.is_available) ? (
                <div className="space-y-3">
                  <p role="alert" className="text-sm text-rose-700">
                    Some items in your cart are unavailable. Adjust or remove them before checkout.
                  </p>
                  <button
                    type="button"
                    disabled
                    className="inline-flex w-full cursor-not-allowed items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white opacity-60"
                  >
                    Proceed to checkout
                  </button>
                </div>
              ) : (
                <Link
                  to="/checkout"
                  className="inline-flex w-full items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
                >
                  Proceed to checkout
                </Link>
              )}

              <Link
                to="/products"
                className="inline-flex w-full items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
              >
                Continue shopping
              </Link>
            </div>
          </aside>
        </div>
      )}
    </section>
  );
}
