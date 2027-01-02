import { useState, type FormEvent } from "react";
import { Link, useSearchParams } from "react-router-dom";

import type { OrderSortField, OrderStatus, SortOrder } from "../api/types";
import { formatPrice, formatRecordCount, formatTimestamp } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { OrderStatusBadge } from "../components/orders/OrderStatusBadge";
import { useAdminOrders } from "../hooks/useAdminOrders";
import {
  adminOrderSortOptions,
  hasActiveAdminOrderFilters,
  orderSortOptionValue,
  orderStatusOptions,
  parseAdminOrderSearchParams,
  parseAdminOrderSortOption,
  parseOrderStatus,
} from "../orders/orderQuery";

interface OrderFilterValues {
  status: OrderStatus | undefined;
  userId: number | undefined;
}

interface OrderFilterFormProps {
  initialStatus: OrderStatus | undefined;
  initialUserId: number | undefined;
  hasActiveFilters: boolean;
  onApplyFilters: (values: OrderFilterValues) => void;
  onClearAll: () => void;
}

function OrderFilterForm({
  initialStatus,
  initialUserId,
  hasActiveFilters,
  onApplyFilters,
  onClearAll,
}: OrderFilterFormProps) {
  const [statusValue, setStatusValue] = useState(initialStatus ?? "");
  const [userIdValue, setUserIdValue] = useState(
    initialUserId === undefined ? "" : String(initialUserId),
  );
  const [userIdError, setUserIdError] = useState<string | null>(null);

  const handleSubmit = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    const trimmedUserId = userIdValue.trim();
    if (trimmedUserId.length > 0 && parsePositiveInteger(trimmedUserId) === undefined) {
      setUserIdError("Enter a positive whole customer ID.");
      return;
    }
    setUserIdError(null);
    onApplyFilters({
      status: parseOrderStatus(statusValue),
      userId: parsePositiveInteger(trimmedUserId === "" ? null : trimmedUserId),
    });
  };

  return (
    <form
      aria-label="Order filters"
      onSubmit={handleSubmit}
      noValidate
      className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
    >
      <div>
        <h2 className="text-base font-semibold text-slate-900">Filters</h2>
        <p className="mt-1 text-sm text-slate-500">
          Narrow orders by status and customer ID.
        </p>
      </div>

      <div className="grid gap-4 md:grid-cols-3">
        <div className="space-y-1.5">
          <label
            htmlFor="admin-order-status"
            className="block text-sm font-medium text-slate-800"
          >
            Order status
          </label>
          <select
            id="admin-order-status"
            name="admin-order-status"
            value={statusValue}
            onChange={(event) => {
              setStatusValue(event.target.value);
            }}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          >
            <option value="">All statuses</option>
            {orderStatusOptions.map((option) => (
              <option key={option.value} value={option.value}>
                {option.label}
              </option>
            ))}
          </select>
        </div>

        <div className="space-y-1.5">
          <label
            htmlFor="admin-order-user-id"
            className="block text-sm font-medium text-slate-800"
          >
            Customer ID
          </label>
          <input
            id="admin-order-user-id"
            name="admin-order-user-id"
            type="text"
            inputMode="numeric"
            value={userIdValue}
            onChange={(event) => {
              setUserIdValue(event.target.value);
              setUserIdError(null);
            }}
            maxLength={16}
            placeholder="Any customer"
            aria-invalid={userIdError !== null}
            aria-describedby={userIdError === null ? undefined : "admin-order-user-id-error"}
            className={`block w-full rounded-xl border px-3.5 py-2.5 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none ${
              userIdError === null
                ? "border-slate-300 bg-white"
                : "border-rose-500 bg-rose-50/40"
            }`}
          />
          {userIdError !== null && (
            <p id="admin-order-user-id-error" className="text-xs text-rose-700">
              {userIdError}
            </p>
          )}
        </div>

        <div className="flex flex-wrap items-end gap-3">
          <button
            type="submit"
            className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Apply filters
          </button>
          <button
            type="button"
            onClick={onClearAll}
            disabled={!hasActiveFilters}
            className="inline-flex items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
          >
            Clear filters
          </button>
        </div>
      </div>
    </form>
  );
}

interface OrderSortSelectProps {
  sortBy: OrderSortField;
  sortOrder: SortOrder;
  onChange: (sortBy: OrderSortField, sortOrder: SortOrder) => void;
}

function OrderSortSelect({ sortBy, sortOrder, onChange }: OrderSortSelectProps) {
  return (
    <div className="flex items-center gap-2">
      <label htmlFor="admin-order-sort" className="text-sm font-medium text-slate-700">
        Sort by
      </label>
      <select
        id="admin-order-sort"
        value={orderSortOptionValue(sortBy, sortOrder)}
        onChange={(event) => {
          const parsed = parseAdminOrderSortOption(event.target.value);
          onChange(parsed.sortBy, parsed.sortOrder);
        }}
        className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
      >
        {adminOrderSortOptions.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function OrdersPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const query = parseAdminOrderSearchParams(searchParams);
  const { state: ordersState, reload: reloadOrders } = useAdminOrders(query);

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleApplyFilters = (values: OrderFilterValues): void => {
    updateSearchParams((params) => {
      if (values.status === undefined) {
        params.delete("status");
      } else {
        params.set("status", values.status);
      }
      if (values.userId === undefined) {
        params.delete("user_id");
      } else {
        params.set("user_id", String(values.userId));
      }
    });
  };

  const handleSortChange = (sortBy: OrderSortField, sortOrder: SortOrder): void => {
    updateSearchParams((params) => {
      if (sortBy === "created_at" && sortOrder === "desc") {
        params.delete("sort_by");
        params.delete("sort_order");
      } else {
        params.set("sort_by", sortBy);
        params.set("sort_order", sortOrder);
      }
    });
  };

  const handleClearAll = (): void => {
    setSearchParams(new URLSearchParams(), { replace: true });
  };

  const handlePageChange = (nextPage: number): void => {
    const next = new URLSearchParams(searchParams);
    if (nextPage <= 1) {
      next.delete("page");
    } else {
      next.set("page", String(nextPage));
    }
    setSearchParams(next, { replace: true });
  };

  const hasActiveFilters = hasActiveAdminOrderFilters(query);
  const filterKey = `${query.status ?? ""}|${query.userId ?? ""}`;
  const totalItems =
    ordersState.status === "success"
      ? (ordersState.pagination?.total_items ?? ordersState.orders.length)
      : 0;
  const totalPages =
    ordersState.status === "success" ? (ordersState.pagination?.total_pages ?? 0) : 0;

  return (
    <section className="space-y-6">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">
          Operations
        </p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Orders</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Review customer orders, progress fulfillment, verify payments, and manage cancellations.
        </p>
      </header>

      <OrderFilterForm
        key={filterKey}
        initialStatus={query.status}
        initialUserId={query.userId}
        hasActiveFilters={hasActiveFilters}
        onApplyFilters={handleApplyFilters}
        onClearAll={handleClearAll}
      />

      <section aria-labelledby="admin-order-results-heading" className="space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 id="admin-order-results-heading" className="sr-only">
              Order results
            </h2>
            <p aria-live="polite" className="text-sm font-medium text-slate-600">
              {ordersState.status === "success"
                ? formatRecordCount(totalItems, "order", "orders")
                : ordersState.status === "loading"
                  ? "Loading orders..."
                  : "Orders unavailable"}
            </p>
          </div>
          <OrderSortSelect
            sortBy={query.sortBy}
            sortOrder={query.sortOrder}
            onChange={handleSortChange}
          />
        </div>

        {ordersState.status === "loading" && (
          <div role="status" aria-live="polite" className="space-y-3">
            {[0, 1, 2].map((item) => (
              <div
                key={item}
                className="h-20 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
              />
            ))}
          </div>
        )}

        {ordersState.status === "error" && (
          <div
            role="alert"
            className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
          >
            <p>{ordersState.message}</p>
            <button
              type="button"
              onClick={reloadOrders}
              className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
          </div>
        )}

        {ordersState.status === "success" && ordersState.orders.length === 0 && (
          <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
            {query.page > 1 && totalPages > 0 ? (
              <>
                <h2 className="text-lg font-semibold text-slate-900">
                  This page has no orders
                </h2>
                <p className="mt-2 text-sm text-slate-600">
                  The order list has fewer pages than the one requested.
                </p>
                <button
                  type="button"
                  onClick={() => {
                    handlePageChange(1);
                  }}
                  className="mt-4 inline-flex rounded-lg bg-brand-600 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
                >
                  Return to first page
                </button>
              </>
            ) : (
              <>
                <h2 className="text-lg font-semibold text-slate-900">No orders found</h2>
                <p className="mt-2 text-sm text-slate-600">
                  {hasActiveFilters
                    ? "Try a different order status or customer ID."
                    : "Customer orders will appear here after checkout."}
                </p>
              </>
            )}
          </div>
        )}

        {ordersState.status === "success" && ordersState.orders.length > 0 && (
          <>
            <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
              <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                <caption className="sr-only">Administrative order list</caption>
                <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                  <tr>
                    <th scope="col" className="px-4 py-3">
                      Order
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Customer
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Status
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Total
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Placed
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Actions
                    </th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100">
                  {ordersState.orders.map((order) => {
                    const itemQuantity = order.items.reduce(
                      (total, item) => total + item.quantity,
                      0,
                    );
                    return (
                      <tr key={order.id} className="align-middle">
                        <td className="px-4 py-3">
                          <Link
                            to={`/orders/${String(order.id)}`}
                            className="font-semibold text-slate-900 hover:text-brand-700"
                          >
                            Order #{order.id}
                          </Link>
                          <p className="text-xs text-slate-500">
                            {formatRecordCount(itemQuantity, "item", "items")}
                          </p>
                        </td>
                        <td className="px-4 py-3 text-slate-600">
                          Customer #{order.user_id}
                        </td>
                        <td className="px-4 py-3">
                          <OrderStatusBadge status={order.status} />
                        </td>
                        <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                          {formatPrice(order.total_amount)}
                        </td>
                        <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                          {formatTimestamp(order.created_at)}
                        </td>
                        <td className="px-4 py-3 text-right">
                          <Link
                            to={`/orders/${String(order.id)}`}
                            aria-label={`View order #${order.id}`}
                            className="inline-flex rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
                          >
                            View details
                          </Link>
                        </td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>

            {totalPages > 1 && (
              <nav
                aria-label="Order pagination"
                className="flex flex-wrap items-center justify-between gap-3 rounded-2xl border border-slate-200 bg-white px-4 py-3 shadow-sm"
              >
                <button
                  type="button"
                  disabled={query.page <= 1}
                  onClick={() => {
                    handlePageChange(query.page - 1);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                >
                  Previous
                </button>
                <p className="text-sm text-slate-600">
                  Page {query.page} of {totalPages}
                </p>
                <button
                  type="button"
                  disabled={query.page >= totalPages}
                  onClick={() => {
                    handlePageChange(query.page + 1);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                >
                  Next
                </button>
              </nav>
            )}
          </>
        )}
      </section>
    </section>
  );
}
