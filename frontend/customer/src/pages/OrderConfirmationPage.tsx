import { Link, useParams } from "react-router-dom";

import { formatPrice } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { formatAddressLines, formatOrderDate, formatOrderStatus } from "../checkout/format";
import { useOrder } from "../hooks/useOrder";

export function OrderConfirmationPage() {
  const params = useParams();
  const rawId = params.id;
  const orderId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state, retry } = useOrder(orderId);

  if (state.status === "loading") {
    return (
      <section
        role="status"
        aria-live="polite"
        className="mx-auto max-w-3xl space-y-4 rounded-2xl border border-slate-200 bg-white p-8 shadow-sm"
      >
        <p className="text-sm font-medium text-slate-600">Loading your order confirmation...</p>
        <div className="h-24 animate-pulse rounded-xl bg-slate-100" />
        <div className="h-40 animate-pulse rounded-xl bg-slate-100" />
      </section>
    );
  }

  if (state.status === "not_found") {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
        <p className="text-sm font-semibold tracking-[0.2em] text-brand-700 uppercase">Orders</p>
        <h1 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">Order not found</h1>
        <p className="mt-3 text-sm leading-6 text-slate-600">
          This order does not exist or is not available for your account.
        </p>
        <Link
          to="/products"
          className="mt-6 inline-flex items-center rounded-lg bg-brand-600 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
        >
          Back to products
        </Link>
      </section>
    );
  }

  if (state.status === "error") {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-rose-200 bg-rose-50 p-6 text-sm text-rose-800 shadow-sm">
        <h1 className="text-lg font-semibold">Unable to load this order</h1>
        <p role="alert" className="mt-2">
          {state.message}
        </p>
        <div className="mt-4 flex flex-wrap gap-3">
          <button
            type="button"
            onClick={retry}
            className="inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try again
          </button>
          <Link
            to="/products"
            className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
          >
            Back to products
          </Link>
        </div>
      </section>
    );
  }

  const { order } = state;
  const shippingAddress = order.shipping_address;

  return (
    <article className="space-y-8">
      <section className="rounded-2xl border border-emerald-200 bg-emerald-50/60 p-6 shadow-sm sm:p-8">
        <p className="text-xs font-semibold tracking-[0.2em] text-emerald-700 uppercase">Order confirmation</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Order confirmed</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-700 sm:text-base">
          Thank you for your order. Order #{order.id} has been placed and is currently{" "}
          {order.status.toLowerCase()}.
        </p>
        <dl className="mt-5 flex flex-wrap gap-x-8 gap-y-2 text-sm">
          <div>
            <dt className="inline text-slate-600">Order number: </dt>
            <dd className="inline font-semibold text-slate-900">#{order.id}</dd>
          </div>
          <div>
            <dt className="inline text-slate-600">Placed: </dt>
            <dd className="inline font-medium text-slate-900">{formatOrderDate(order.created_at)}</dd>
          </div>
          <div>
            <dt className="inline text-slate-600">Status: </dt>
            <dd className="inline">
              <span className="rounded-full bg-white px-2.5 py-0.5 text-xs font-semibold text-emerald-700 ring-1 ring-emerald-200">
                {formatOrderStatus(order.status)}
              </span>
            </dd>
          </div>
        </dl>
      </section>

      <div className="grid gap-8 lg:grid-cols-[minmax(0,1fr)_20rem] lg:items-start">
        <section aria-labelledby="order-items-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
          <h2 id="order-items-heading" className="text-base font-semibold text-slate-900">
            Items
          </h2>
          <ul className="mt-4 divide-y divide-slate-200">
            {order.items.map((item) => (
              <li key={item.id} className="flex flex-col gap-2 py-4 first:pt-0 last:pb-0 sm:flex-row sm:items-start sm:justify-between">
                <div className="min-w-0">
                  <Link
                    to={`/products/${item.product_id}`}
                    className="text-sm font-semibold text-slate-900 hover:text-brand-700"
                  >
                    {item.product_name}
                  </Link>
                  <p className="mt-1 text-xs text-slate-500">SKU {item.product_sku}</p>
                  <p className="mt-1 text-sm text-slate-600">
                    Qty {item.quantity} &times; {formatPrice(item.unit_price)}
                  </p>
                </div>
                <p className="shrink-0 text-sm font-semibold text-slate-900">{formatPrice(item.line_total)}</p>
              </li>
            ))}
          </ul>
        </section>

        <div className="space-y-6">
          <section aria-labelledby="order-address-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
            <h2 id="order-address-heading" className="text-base font-semibold text-slate-900">
              Shipping address
            </h2>
            <div className="mt-3 space-y-1 text-sm text-slate-600">
              <p className="font-medium text-slate-900">{shippingAddress.recipient_name}</p>
              <p>{shippingAddress.phone}</p>
              {formatAddressLines(shippingAddress).map((line, index) => (
                <p key={index}>{line}</p>
              ))}
            </div>
          </section>

          <section aria-labelledby="order-total-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
            <h2 id="order-total-heading" className="text-base font-semibold text-slate-900">
              Order total
            </h2>
            <dl className="mt-3 space-y-2 text-sm">
              <div className="flex items-center justify-between gap-3 text-slate-600">
                <dt>Subtotal</dt>
                <dd className="font-medium text-slate-900">{formatPrice(order.subtotal)}</dd>
              </div>
              <div className="flex items-center justify-between gap-3 border-t border-slate-200 pt-2 text-base">
                <dt className="font-semibold text-slate-900">Total</dt>
                <dd className="font-semibold text-slate-900">{formatPrice(order.total_amount)}</dd>
              </div>
            </dl>
          </section>
        </div>
      </div>

      <div className="flex flex-wrap gap-3">
        <Link
          to="/products"
          className="inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
        >
          Continue shopping
        </Link>
      </div>
    </article>
  );
}
