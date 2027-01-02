import { useState } from "react";
import { Link, useParams, useSearchParams } from "react-router-dom";

import { updateAdminOrderStatus } from "../api/orders";
import type { OrderStatus } from "../api/types";
import { useAuth } from "../auth/useAuth";
import { formatPrice, formatRecordCount, formatTimestamp } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { OrderPaymentsSection } from "../components/orders/OrderPaymentsSection";
import { OrderStatusActions } from "../components/orders/OrderStatusActions";
import { OrderStatusBadge } from "../components/orders/OrderStatusBadge";
import { useAdminOrder } from "../hooks/useAdminOrder";
import { formatAddressLines, formatOrderStatus } from "../orders/format";
import { parseOrderPaymentSearchParams } from "../orders/orderQuery";

export function OrderDetailPage() {
  const params = useParams();
  const [searchParams, setSearchParams] = useSearchParams();
  const { hasPermission } = useAuth();
  const rawId = params.id;
  const orderId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state: orderState, retry: retryOrder, replaceOrder } = useAdminOrder(orderId);
  const [notice, setNotice] = useState<string | null>(null);
  const paymentParams = parseOrderPaymentSearchParams(searchParams);
  const canManagePayments = hasPermission("manage_payments");

  const handlePaymentPageChange = (nextPage: number): void => {
    const next = new URLSearchParams(searchParams);
    if (nextPage <= 1) {
      next.delete("page");
    } else {
      next.set("page", String(nextPage));
    }
    setSearchParams(next, { replace: true });
  };

  const handleUpdateStatus = async (status: OrderStatus): Promise<void> => {
    if (orderId === null || orderState.status !== "success") {
      return;
    }
    const response = await updateAdminOrderStatus(orderId, { status });
    replaceOrder(response.data);
    setNotice(
      response.data.status === "cancelled"
        ? "Order cancelled. Reserved stock has been released."
        : `Order status updated to ${formatOrderStatus(response.data.status)}.`,
    );
  };

  const invalidOrder = orderId === null || orderState.status === "not_found";
  const orderError = orderState.status === "error" ? orderState.message : null;
  const loading = !invalidOrder && orderError === null && orderState.status === "loading";
  const order = orderState.status === "success" ? orderState.order : null;
  const itemQuantity =
    order === null
      ? 0
      : order.items.reduce((total, item) => total + item.quantity, 0);

  return (
    <section className="space-y-6">
      <header className="flex flex-wrap items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">
            Orders
          </p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">
            Order details
          </h1>
          <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
            Review order items, update fulfillment status, cancel eligible orders, and verify
            payments.
          </p>
        </div>
        <Link
          to="/orders"
          className="inline-flex items-center rounded-lg border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
        >
          Back to orders
        </Link>
      </header>

      {notice !== null && (
        <div
          role="status"
          className="flex flex-wrap items-center justify-between gap-3 rounded-xl border border-emerald-200 bg-emerald-50 px-4 py-3 text-sm text-emerald-800"
        >
          <span>{notice}</span>
          <button
            type="button"
            onClick={() => {
              setNotice(null);
            }}
            className="font-semibold text-emerald-900 underline underline-offset-2"
          >
            Dismiss
          </button>
        </div>
      )}

      {invalidOrder && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h2 className="text-xl font-bold tracking-tight text-slate-900">Order not found</h2>
          <p className="mt-2 text-sm text-slate-600">
            This order does not exist or could not be loaded.
          </p>
          <Link
            to="/orders"
            className="mt-5 inline-flex rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Back to orders
          </Link>
        </div>
      )}

      {orderError !== null && (
        <div
          role="alert"
          className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
        >
          <p>{orderError}</p>
          <div className="mt-3 flex flex-wrap gap-3">
            <button
              type="button"
              onClick={retryOrder}
              className="inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
            <Link
              to="/orders"
              className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
            >
              Back to orders
            </Link>
          </div>
        </div>
      )}

      {loading && (
        <div
          role="status"
          aria-live="polite"
          className="rounded-2xl border border-slate-200 bg-white p-8 text-sm font-medium text-slate-600 shadow-sm"
        >
          Loading order details...
        </div>
      )}

      {order !== null && (
        <>
          <section
            aria-labelledby="order-summary-heading"
            className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
          >
            <div className="flex flex-wrap items-start justify-between gap-4">
              <div>
                <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">
                  Order
                </p>
                <h2
                  id="order-summary-heading"
                  className="mt-1 text-2xl font-bold tracking-tight text-slate-900"
                >
                  Order #{order.id}
                </h2>
                <p className="mt-1 text-sm text-slate-600">
                  Placed {formatTimestamp(order.created_at)}
                </p>
              </div>
              <OrderStatusBadge status={order.status} />
            </div>

            {order.status === "cancelled" && (
              <div
                role="status"
                className="mt-4 rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
              >
                This order was cancelled
                {order.cancelled_at === null
                  ? "."
                  : ` on ${formatTimestamp(order.cancelled_at)}.`}
              </div>
            )}

            <dl className="mt-5 grid gap-4 sm:grid-cols-2 xl:grid-cols-4">
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Customer
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  Customer #{order.user_id}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Items
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {formatRecordCount(itemQuantity, "item", "items")}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Total
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {formatPrice(order.total_amount)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Last updated
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {formatTimestamp(order.updated_at)}
                </dd>
              </div>
            </dl>
          </section>

          <OrderStatusActions order={order} onUpdateStatus={handleUpdateStatus} />

          <div className="grid gap-6 lg:grid-cols-[minmax(0,1fr)_20rem] lg:items-start">
            <section
              aria-labelledby="order-items-heading"
              className="rounded-2xl border border-slate-200 bg-white shadow-sm"
            >
              <div className="border-b border-slate-200 px-5 py-4">
                <h2
                  id="order-items-heading"
                  className="text-base font-semibold text-slate-900"
                >
                  Items
                </h2>
              </div>
              <div className="overflow-x-auto">
                <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                  <caption className="sr-only">Order items</caption>
                  <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                    <tr>
                      <th scope="col" className="px-4 py-3">
                        Product
                      </th>
                      <th scope="col" className="px-4 py-3 text-right">
                        Unit price
                      </th>
                      <th scope="col" className="px-4 py-3 text-right">
                        Quantity
                      </th>
                      <th scope="col" className="px-4 py-3 text-right">
                        Line total
                      </th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {order.items.map((item) => (
                      <tr key={item.id} className="align-middle">
                        <td className="px-4 py-3">
                          <p className="font-semibold text-slate-900">{item.product_name}</p>
                          <p className="text-xs text-slate-500">SKU: {item.product_sku}</p>
                        </td>
                        <td className="px-4 py-3 text-right whitespace-nowrap text-slate-600">
                          {formatPrice(item.unit_price)}
                        </td>
                        <td className="px-4 py-3 text-right whitespace-nowrap text-slate-600">
                          {item.quantity}
                        </td>
                        <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                          {formatPrice(item.line_total)}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </section>

            <div className="space-y-6">
              <section
                aria-labelledby="order-address-heading"
                className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
              >
                <h2
                  id="order-address-heading"
                  className="text-base font-semibold text-slate-900"
                >
                  Shipping address
                </h2>
                <div className="mt-3 space-y-1 text-sm text-slate-600">
                  <p className="font-medium text-slate-900">
                    {order.shipping_address.recipient_name}
                  </p>
                  <p>{order.shipping_address.phone}</p>
                  {formatAddressLines(order.shipping_address).map((line, index) => (
                    <p key={index}>{line}</p>
                  ))}
                </div>
              </section>

              <section
                aria-labelledby="order-total-heading"
                className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
              >
                <h2 id="order-total-heading" className="text-base font-semibold text-slate-900">
                  Order total
                </h2>
                <dl className="mt-3 space-y-2 text-sm">
                  <div className="flex items-center justify-between gap-3 text-slate-600">
                    <dt>Subtotal</dt>
                    <dd className="font-medium text-slate-900">
                      {formatPrice(order.subtotal)}
                    </dd>
                  </div>
                  <div className="flex items-center justify-between gap-3 border-t border-slate-200 pt-2 text-base">
                    <dt className="font-semibold text-slate-900">Total</dt>
                    <dd className="font-semibold text-slate-900">
                      {formatPrice(order.total_amount)}
                    </dd>
                  </div>
                </dl>
              </section>
            </div>
          </div>

          <OrderPaymentsSection
            orderId={order.id}
            canManagePayments={canManagePayments}
            params={paymentParams}
            onPageChange={handlePaymentPageChange}
          />
        </>
      )}
    </section>
  );
}
