import { useState } from "react";
import { Link, useParams } from "react-router-dom";

import { buildOrderTracking } from "../account/orderTracking";
import { ApiError } from "../api/errors";
import { cancelOrder } from "../api/orders";
import { parsePositiveInteger } from "../catalog/productQuery";
import { formatPrice } from "../catalog/format";
import { formatAddressLines, formatOrderDate } from "../checkout/format";
import { OrderStatusBadge } from "../components/account/OrderStatusBadge";
import { useOrder } from "../hooks/useOrder";

export function OrderDetailPage() {
  const params = useParams();
  const rawId = params.id;
  const orderId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state, retry, replaceOrder } = useOrder(orderId);
  const [cancelling, setCancelling] = useState(false);
  const [cancelError, setCancelError] = useState<string | null>(null);

  const handleCancel = async (): Promise<void> => {
    if (state.status !== "success" || cancelling) {
      return;
    }
    setCancelError(null);
    setCancelling(true);
    try {
      const response = await cancelOrder(state.order.id);
      replaceOrder(response.data);
    } catch (caught: unknown) {
      setCancelError(
        caught instanceof ApiError ? caught.message : "Unable to cancel this order. Please try again.",
      );
    } finally {
      setCancelling(false);
    }
  };

  if (state.status === "loading") {
    return (
      <section
        role="status"
        aria-live="polite"
        className="space-y-4 rounded-2xl border border-slate-200 bg-white p-8 shadow-sm"
      >
        <p className="text-sm font-medium text-slate-600">Loading order details...</p>
        <div className="h-24 animate-pulse rounded-xl bg-slate-100" />
        <div className="h-40 animate-pulse rounded-xl bg-slate-100" />
      </section>
    );
  }

  if (state.status === "not_found") {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
        <h2 className="text-2xl font-bold tracking-tight text-slate-900">Order not found</h2>
        <p className="mt-3 text-sm leading-6 text-slate-600">
          This order does not exist or is not available for your account.
        </p>
        <div className="mt-6 flex flex-wrap justify-center gap-3">
          <Link
            to="/account/orders"
            className="inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Back to orders
          </Link>
          <Link
            to="/products"
            className="inline-flex items-center rounded-lg border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
          >
            Browse products
          </Link>
        </div>
      </section>
    );
  }

  if (state.status === "error") {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-rose-200 bg-rose-50 p-6 text-sm text-rose-800 shadow-sm">
        <h2 className="text-lg font-semibold">Unable to load this order</h2>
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
            to="/account/orders"
            className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
          >
            Back to orders
          </Link>
        </div>
      </section>
    );
  }

  const { order } = state;
  const trackingSteps = buildOrderTracking(order.status);
  const shippingAddress = order.shipping_address;

  return (
    <article className="space-y-8">
      <div className="flex flex-wrap items-center justify-between gap-3">
        <Link
          to="/account/orders"
          className="text-sm font-semibold text-brand-700 hover:text-brand-800"
        >
          Back to orders
        </Link>
      </div>

      <header className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm">
        <div className="flex flex-wrap items-start justify-between gap-4">
          <div>
            <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Order details</p>
            <h2 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">Order #{order.id}</h2>
            <p className="mt-2 text-sm text-slate-600">Placed {formatOrderDate(order.created_at)}</p>
          </div>
          <OrderStatusBadge status={order.status} />
        </div>

        {order.status === "cancelled" && (
          <div
            role="status"
            className="mt-4 rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
          >
            This order was cancelled
            {order.cancelled_at === null ? "." : ` on ${formatOrderDate(order.cancelled_at)}.`}
          </div>
        )}
      </header>

      {order.status !== "cancelled" && trackingSteps.length > 0 && (
        <section aria-labelledby="order-tracking-heading" className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm">
          <h3 id="order-tracking-heading" className="text-base font-semibold text-slate-900">
            Order tracking
          </h3>
          <ol className="mt-5 space-y-4">
            {trackingSteps.map((step) => (
              <li
                key={step.status}
                aria-current={step.state === "current" ? "step" : undefined}
                className="flex items-start gap-3"
              >
                <span
                  aria-hidden="true"
                  className={`mt-0.5 flex size-6 shrink-0 items-center justify-center rounded-full border text-xs font-semibold ${
                    step.state === "completed"
                      ? "border-brand-600 bg-brand-600 text-white"
                      : step.state === "current"
                        ? "border-brand-600 bg-brand-50 text-brand-700"
                        : "border-slate-300 bg-white text-slate-400"
                  }`}
                >
                  {step.state === "completed" ? "✓" : "•"}
                </span>
                <div>
                  <p
                    className={`text-sm font-medium ${
                      step.state === "upcoming" ? "text-slate-500" : "text-slate-900"
                    }`}
                  >
                    {step.label}
                  </p>
                  <p className="text-xs text-slate-500">
                    {step.state === "completed"
                      ? "Completed"
                      : step.state === "current"
                        ? "Current stage"
                        : "Upcoming"}
                  </p>
                </div>
              </li>
            ))}
          </ol>
        </section>
      )}

      <div className="grid gap-8 lg:grid-cols-[minmax(0,1fr)_20rem] lg:items-start">
        <section aria-labelledby="order-detail-items-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
          <h3 id="order-detail-items-heading" className="text-base font-semibold text-slate-900">
            Items
          </h3>
          <ul className="mt-4 divide-y divide-slate-200">
            {order.items.map((item) => (
              <li
                key={item.id}
                className="flex flex-col gap-2 py-4 first:pt-0 last:pb-0 sm:flex-row sm:items-start sm:justify-between"
              >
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
          <section aria-labelledby="order-detail-address-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
            <h3 id="order-detail-address-heading" className="text-base font-semibold text-slate-900">
              Shipping address
            </h3>
            <div className="mt-3 space-y-1 text-sm text-slate-600">
              <p className="font-medium text-slate-900">{shippingAddress.recipient_name}</p>
              <p>{shippingAddress.phone}</p>
              {formatAddressLines(shippingAddress).map((line, index) => (
                <p key={index}>{line}</p>
              ))}
            </div>
          </section>

          <section aria-labelledby="order-detail-total-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
            <h3 id="order-detail-total-heading" className="text-base font-semibold text-slate-900">
              Order total
            </h3>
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

          {order.status === "pending" && (
            <section aria-labelledby="order-cancel-heading" className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
              <h3 id="order-cancel-heading" className="text-base font-semibold text-slate-900">
                Cancel order
              </h3>
              <p className="mt-2 text-sm leading-6 text-slate-600">
                Pending orders can be cancelled before they are confirmed.
              </p>
              {cancelError !== null && (
                <div
                  role="alert"
                  className="mt-3 rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
                >
                  {cancelError}
                </div>
              )}
              <button
                type="button"
                disabled={cancelling}
                onClick={() => {
                  void handleCancel();
                }}
                className="mt-4 inline-flex w-full items-center justify-center rounded-xl border border-rose-300 bg-white px-4 py-2.5 text-sm font-semibold text-rose-700 transition-colors hover:border-rose-400 hover:bg-rose-50 disabled:cursor-not-allowed disabled:opacity-60"
              >
                {cancelling ? "Cancelling order..." : "Cancel order"}
              </button>
            </section>
          )}
        </div>
      </div>
    </article>
  );
}
