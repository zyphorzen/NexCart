import { useState } from "react";

import { ApiError } from "../../api/errors";
import type { Order, OrderStatus } from "../../api/types";
import { allowedOrderTransitions, orderStatusActionLabel } from "../../orders/orderStatus";

interface OrderStatusActionsProps {
  order: Order;
  onUpdateStatus: (status: OrderStatus) => Promise<void>;
}

export function OrderStatusActions({ order, onUpdateStatus }: OrderStatusActionsProps) {
  const [pendingStatus, setPendingStatus] = useState<OrderStatus | null>(null);
  const [confirmingCancellation, setConfirmingCancellation] = useState(false);
  const [errorMessage, setErrorMessage] = useState<string | null>(null);

  const transitions = allowedOrderTransitions(order.status);
  const forwardTransitions = transitions.filter((status) => status !== "cancelled");
  const canCancel = transitions.includes("cancelled");

  const updateStatus = async (status: OrderStatus): Promise<void> => {
    setErrorMessage(null);
    setPendingStatus(status);
    try {
      await onUpdateStatus(status);
      setConfirmingCancellation(false);
    } catch (caught: unknown) {
      setErrorMessage(
        caught instanceof ApiError
          ? caught.message
          : "Unable to update this order. Please try again.",
      );
    } finally {
      setPendingStatus(null);
    }
  };

  return (
    <section
      aria-labelledby="order-actions-heading"
      className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
    >
      <h2 id="order-actions-heading" className="text-lg font-semibold text-slate-900">
        Order actions
      </h2>
      <p className="mt-1 text-sm text-slate-500">
        Move this order through fulfillment or cancel it before dispatch.
      </p>

      {errorMessage !== null && (
        <div
          role="alert"
          className="mt-4 rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
        >
          {errorMessage}
        </div>
      )}

      {transitions.length === 0 ? (
        <p className="mt-4 text-sm text-slate-600">
          This order is in a final state and cannot be changed.
        </p>
      ) : (
        <>
          {forwardTransitions.length > 0 && (
            <div className="mt-5">
              <h3 className="text-sm font-semibold text-slate-800">Next status</h3>
              <div className="mt-3 flex flex-wrap gap-3">
                {forwardTransitions.map((status) => (
                  <button
                    key={status}
                    type="button"
                    disabled={pendingStatus !== null}
                    onClick={() => {
                      void updateStatus(status);
                    }}
                    className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
                  >
                    {pendingStatus === status ? "Updating..." : orderStatusActionLabel(status)}
                  </button>
                ))}
              </div>
            </div>
          )}

          {canCancel && (
            <div className="mt-5 rounded-xl border border-rose-200 bg-rose-50/60 p-4">
              <h3 className="text-sm font-semibold text-rose-900">Cancellation</h3>
              <p className="mt-1 text-sm text-rose-800">
                Cancelling order #{order.id} releases reserved stock and cannot be undone.
              </p>

              {!confirmingCancellation ? (
                <button
                  type="button"
                  disabled={pendingStatus !== null}
                  onClick={() => {
                    setErrorMessage(null);
                    setConfirmingCancellation(true);
                  }}
                  className="mt-3 inline-flex items-center justify-center rounded-xl border border-rose-300 bg-white px-4 py-2.5 text-sm font-semibold text-rose-700 transition-colors hover:border-rose-400 hover:bg-rose-50 disabled:cursor-not-allowed disabled:opacity-60"
                >
                  Cancel order
                </button>
              ) : (
                <div className="mt-3 space-y-3">
                  <p className="text-sm font-medium text-rose-900">
                    Confirm cancellation of order #{order.id}?
                  </p>
                  <div className="flex flex-wrap gap-3">
                    <button
                      type="button"
                      disabled={pendingStatus !== null}
                      onClick={() => {
                        void updateStatus("cancelled");
                      }}
                      className="inline-flex items-center justify-center rounded-xl bg-rose-700 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-rose-800 disabled:cursor-not-allowed disabled:opacity-60"
                    >
                      {pendingStatus === "cancelled" ? "Cancelling..." : "Confirm cancellation"}
                    </button>
                    <button
                      type="button"
                      disabled={pendingStatus !== null}
                      onClick={() => {
                        setConfirmingCancellation(false);
                        setErrorMessage(null);
                      }}
                      className="inline-flex items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
                    >
                      Keep order
                    </button>
                  </div>
                </div>
              )}
            </div>
          )}
        </>
      )}
    </section>
  );
}
