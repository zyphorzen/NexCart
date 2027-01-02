import { apiClient, type QueryValue } from "./index";
import type { AdminPaymentListQuery, ApiResponse, Payment } from "./types";

function toQueryRecord(query: AdminPaymentListQuery): Record<string, QueryValue> {
  const record: Record<string, QueryValue> = {};
  if (query.page !== undefined) {
    record.page = query.page;
  }
  if (query.per_page !== undefined) {
    record.per_page = query.per_page;
  }
  if (query.status !== undefined) {
    record.status = query.status;
  }
  if (query.order_id !== undefined) {
    record.order_id = query.order_id;
  }
  if (query.user_id !== undefined) {
    record.user_id = query.user_id;
  }
  if (query.provider !== undefined) {
    record.provider = query.provider;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function fetchAdminPayments(
  query: AdminPaymentListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<Payment[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<Payment[]>("/admin/payments", options);
}

export function fetchAdminPayment(
  paymentId: number,
  signal?: AbortSignal,
): Promise<ApiResponse<Payment>> {
  return apiClient.get<Payment>(
    "/admin/payments/" + String(paymentId),
    signal === undefined ? {} : { signal },
  );
}

export function verifyAdminPayment(paymentId: number): Promise<ApiResponse<Payment>> {
  return apiClient.post<Payment>("/admin/payments/" + String(paymentId) + "/verify");
}
