import { useState } from "react";

import { ApiError } from "../../api/errors";
import { verifyAdminPayment } from "../../api/payments";
import { formatRecordCount, formatTimestamp } from "../../catalog/format";
import { useOrderPayments } from "../../hooks/useOrderPayments";
import { formatPaymentAmount, formatPaymentStatus } from "../../orders/format";
import type { OrderPaymentListParams } from "../../orders/orderQuery";
import { PaymentStatusBadge } from "./PaymentStatusBadge";

interface OrderPaymentsSectionProps {
  orderId: number | null;
  canManagePayments: boolean;
  params: OrderPaymentListParams;
  onPageChange: (nextPage: number) => void;
}

export function OrderPaymentsSection({
  orderId,
  canManagePayments,
  params,
  onPageChange,
}: OrderPaymentsSectionProps) {
  const { state, reload, replacePayment } = useOrderPayments(
    canManagePayments ? orderId : null,
    params,
  );
  const [verifyingPaymentId, setVerifyingPaymentId] = useState<number | null>(null);
  const [notice, setNotice] = useState<string | null>(null);
  const [actionError, setActionError] = useState<string | null>(null);

  const handleVerifyPayment = async (paymentId: number): Promise<void> => {
    setActionError(null);
    setNotice(null);
    setVerifyingPaymentId(paymentId);
    try {
      const response = await verifyAdminPayment(paymentId);
      replacePayment(response.data);
      setNotice(
        `Payment #${String(response.data.id)} verified: ${formatPaymentStatus(response.data.status)}.`,
      );
    } catch (caught: unknown) {
      setActionError(
        caught instanceof ApiError
          ? caught.message
          : "Unable to verify this payment. Please try again.",
      );
    } finally {
      setVerifyingPaymentId(null);
    }
  };

  const totalPayments =
    state.status === "success"
      ? (state.pagination?.total_items ?? state.payments.length)
      : 0;
  const totalPages = state.status === "success" ? (state.pagination?.total_pages ?? 0) : 0;

  return (
    <section aria-labelledby="order-payments-heading" className="space-y-4">
      <div>
        <h2
          id="order-payments-heading"
          className="text-xl font-bold tracking-tight text-slate-900"
        >
          Payments
        </h2>
        {canManagePayments ? (
          <p aria-live="polite" className="mt-1 text-sm font-medium text-slate-600">
            {state.status === "success"
              ? formatRecordCount(totalPayments, "payment", "payments")
              : state.status === "loading"
                ? "Loading payments..."
                : "Payments unavailable"}
          </p>
        ) : (
          <p className="mt-1 text-sm text-slate-600">
            Payment details require the manage payments permission.
          </p>
        )}
      </div>

      {!canManagePayments ? (
        <div className="rounded-2xl border border-slate-200 bg-white p-6 text-sm text-slate-600 shadow-sm">
          Your administrator account can manage orders but cannot view or verify payments.
        </div>
      ) : (
        <>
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

          {actionError !== null && (
            <div
              role="alert"
              className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
            >
              {actionError}
            </div>
          )}

          {state.status === "loading" && (
            <div role="status" aria-live="polite" className="space-y-3">
              {[0, 1].map((row) => (
                <div
                  key={row}
                  className="h-16 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
                />
              ))}
            </div>
          )}

          {state.status === "error" && (
            <div
              role="alert"
              className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
            >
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

          {state.status === "success" && state.payments.length === 0 && (
            <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
              {params.page > 1 && totalPages > 0 ? (
                <>
                  <h3 className="text-lg font-semibold text-slate-900">
                    This page has no payments
                  </h3>
                  <p className="mt-2 text-sm text-slate-600">
                    The payment history has fewer pages than the one requested.
                  </p>
                  <button
                    type="button"
                    onClick={() => {
                      onPageChange(1);
                    }}
                    className="mt-4 inline-flex rounded-lg bg-brand-600 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
                  >
                    Return to first page
                  </button>
                </>
              ) : (
                <>
                  <h3 className="text-lg font-semibold text-slate-900">
                    No payments recorded
                  </h3>
                  <p className="mt-2 text-sm text-slate-600">
                    Payments initiated by the customer for this order will appear here.
                  </p>
                </>
              )}
            </div>
          )}

          {state.status === "success" && state.payments.length > 0 && (
            <>
              <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
                <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                  <caption className="sr-only">Order payments</caption>
                  <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                    <tr>
                      <th scope="col" className="px-4 py-3">
                        Payment
                      </th>
                      <th scope="col" className="px-4 py-3">
                        Status
                      </th>
                      <th scope="col" className="px-4 py-3 text-right">
                        Amount
                      </th>
                      <th scope="col" className="px-4 py-3">
                        Created
                      </th>
                      <th scope="col" className="px-4 py-3">
                        Paid
                      </th>
                      <th scope="col" className="px-4 py-3 text-right">
                        Actions
                      </th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {state.payments.map((payment) => (
                      <tr key={payment.id} className="align-middle">
                        <td className="px-4 py-3">
                          <p className="font-semibold text-slate-900">
                            Payment #{payment.id}
                          </p>
                          <p className="text-xs text-slate-500">
                            {payment.provider} · {payment.provider_reference}
                          </p>
                        </td>
                        <td className="px-4 py-3">
                          <PaymentStatusBadge status={payment.status} />
                          {payment.failure_reason !== null && (
                            <p className="mt-1 text-xs text-rose-700">
                              {payment.failure_reason}
                            </p>
                          )}
                        </td>
                        <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                          {formatPaymentAmount(payment)}
                        </td>
                        <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                          {formatTimestamp(payment.created_at)}
                        </td>
                        <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                          {payment.paid_at === null
                            ? "Not paid"
                            : formatTimestamp(payment.paid_at)}
                        </td>
                        <td className="px-4 py-3 text-right">
                          {payment.status === "pending" ? (
                            <button
                              type="button"
                              disabled={verifyingPaymentId !== null}
                              onClick={() => {
                                void handleVerifyPayment(payment.id);
                              }}
                              aria-label={`Verify payment #${payment.id}`}
                              className="inline-flex rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
                            >
                              {verifyingPaymentId === payment.id
                                ? "Verifying..."
                                : "Verify payment"}
                            </button>
                          ) : (
                            <span className="text-xs text-slate-400">—</span>
                          )}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>

              {totalPages > 1 && (
                <nav
                  aria-label="Payment pagination"
                  className="flex flex-wrap items-center justify-between gap-3 rounded-2xl border border-slate-200 bg-white px-4 py-3 shadow-sm"
                >
                  <button
                    type="button"
                    disabled={params.page <= 1}
                    onClick={() => {
                      onPageChange(params.page - 1);
                    }}
                    className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                  >
                    Previous
                  </button>
                  <p className="text-sm text-slate-600">
                    Page {params.page} of {totalPages}
                  </p>
                  <button
                    type="button"
                    disabled={params.page >= totalPages}
                    onClick={() => {
                      onPageChange(params.page + 1);
                    }}
                    className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                  >
                    Next
                  </button>
                </nav>
              )}
            </>
          )}
        </>
      )}
    </section>
  );
}
