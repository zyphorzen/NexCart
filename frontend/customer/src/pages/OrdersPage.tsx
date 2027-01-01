import { Link, useSearchParams } from "react-router-dom";

import {
  formatOrderCount,
  hasActiveOrderFilters,
  orderSortOptions,
  orderStatusOptions,
  parseOrderSearchParams,
  parseSortOption,
  sortOptionValue,
} from "../account/orderQuery";
import { formatPrice } from "../catalog/format";
import { formatOrderDate } from "../checkout/format";
import { OrderStatusBadge } from "../components/account/OrderStatusBadge";
import { useOrders } from "../hooks/useOrders";

export function OrdersPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const query = parseOrderSearchParams(searchParams);
  const { state, retry } = useOrders(query);

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleStatusChange = (value: string): void => {
    updateSearchParams((params) => {
      if (value.length > 0) {
        params.set("status", value);
      } else {
        params.delete("status");
      }
    });
  };

  const handleSortChange = (value: string): void => {
    const parsed = parseSortOption(value);
    updateSearchParams((params) => {
      if (parsed.sortBy === "created_at" && parsed.sortOrder === "desc") {
        params.delete("sort_by");
        params.delete("sort_order");
      } else {
        params.set("sort_by", parsed.sortBy);
        params.set("sort_order", parsed.sortOrder);
      }
    });
  };

  const handleClearFilters = (): void => {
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

  const hasActiveFilters = hasActiveOrderFilters(query);
  const totalItems =
    state.status === "success"
      ? (state.pagination?.total_items ?? state.orders.length)
      : 0;
  const totalPages = state.status === "success" ? (state.pagination?.total_pages ?? 0) : 0;

  return (
    <section aria-labelledby="orders-heading" className="space-y-6">
      <div>
        <h2 id="orders-heading" className="text-2xl font-bold tracking-tight text-slate-900">
          Order history
        </h2>
        <p className="mt-2 max-w-2xl text-sm leading-6 text-slate-600">
          Review past purchases, follow delivery progress, and cancel orders that are still pending.
        </p>
      </div>

      <div className="flex flex-wrap items-end justify-between gap-4 rounded-2xl border border-slate-200 bg-white p-4 shadow-sm">
        <div className="flex flex-wrap items-end gap-4">
          <div className="space-y-1.5">
            <label htmlFor="order-status-filter" className="block text-sm font-medium text-slate-700">
              Filter by status
            </label>
            <select
              id="order-status-filter"
              value={query.status ?? ""}
              onChange={(event) => {
                handleStatusChange(event.target.value);
              }}
              className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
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
            <label htmlFor="order-sort" className="block text-sm font-medium text-slate-700">
              Sort by
            </label>
            <select
              id="order-sort"
              value={sortOptionValue(query.sortBy, query.sortOrder)}
              onChange={(event) => {
                handleSortChange(event.target.value);
              }}
              className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
            >
              {orderSortOptions.map((option) => (
                <option key={option.value} value={option.value}>
                  {option.label}
                </option>
              ))}
            </select>
          </div>
        </div>

        <div className="flex items-center gap-3">
          {state.status === "success" && (
            <p aria-live="polite" className="text-sm font-medium text-slate-600">
              {formatOrderCount(totalItems)}
            </p>
          )}
          {hasActiveFilters && (
            <button
              type="button"
              onClick={handleClearFilters}
              className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
            >
              Clear filters
            </button>
          )}
        </div>
      </div>

      {state.status === "loading" && (
        <div role="status" aria-live="polite" className="space-y-4">
          <p className="text-sm font-medium text-slate-600">Loading your orders...</p>
          {[0, 1, 2].map((item) => (
            <div key={item} className="h-28 animate-pulse rounded-2xl border border-slate-200 bg-slate-100" />
          ))}
        </div>
      )}

      {state.status === "error" && (
        <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
          <p>{state.message}</p>
          <button
            type="button"
            onClick={retry}
            className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try again
          </button>
        </div>
      )}

      {state.status === "success" && state.orders.length === 0 && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          {query.page > 1 && totalPages > 0 ? (
            <>
              <h3 className="text-lg font-semibold text-slate-900">This page has no orders</h3>
              <p className="mt-2 text-sm text-slate-600">
                Your order history has fewer pages than the one requested.
              </p>
              <button
                type="button"
                onClick={() => {
                  handlePageChange(1);
                }}
                className="mt-4 inline-flex rounded-lg bg-brand-600 px-4 py-2 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
              >
                Return to first page
              </button>
            </>
          ) : hasActiveFilters ? (
            <>
              <h3 className="text-lg font-semibold text-slate-900">No orders match these filters</h3>
              <p className="mt-2 text-sm text-slate-600">Try a different status or clear the filters.</p>
            </>
          ) : (
            <>
              <h3 className="text-lg font-semibold text-slate-900">No orders yet</h3>
              <p className="mt-2 text-sm text-slate-600">
                When you place an order it will appear here with tracking details.
              </p>
              <Link
                to="/products"
                className="mt-4 inline-flex rounded-lg bg-brand-600 px-4 py-2 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
              >
                Browse products
              </Link>
            </>
          )}
        </div>
      )}

      {state.status === "success" && state.orders.length > 0 && (
        <>
          <ul className="space-y-4">
            {state.orders.map((order) => (
              <li key={order.id}>
                <article className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
                  <div className="flex flex-wrap items-start justify-between gap-3">
                    <div>
                      <h3 className="text-base font-semibold text-slate-900">
                        <Link
                          to={`/account/orders/${order.id}`}
                          className="hover:text-brand-700 focus-visible:outline focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-brand-600"
                        >
                          Order #{order.id}
                        </Link>
                      </h3>
                      <p className="mt-1 text-sm text-slate-600">
                        Placed {formatOrderDate(order.created_at)}
                      </p>
                    </div>
                    <OrderStatusBadge status={order.status} />
                  </div>

                  <dl className="mt-4 flex flex-wrap gap-x-8 gap-y-2 border-t border-slate-200 pt-4 text-sm">
                    <div>
                      <dt className="text-slate-500">Items</dt>
                      <dd className="font-medium text-slate-900">
                        {order.items.reduce((total, item) => total + item.quantity, 0)}
                      </dd>
                    </div>
                    <div>
                      <dt className="text-slate-500">Total</dt>
                      <dd className="font-semibold text-slate-900">{formatPrice(order.total_amount)}</dd>
                    </div>
                  </dl>

                  <Link
                    to={`/account/orders/${order.id}`}
                    className="mt-4 inline-flex text-sm font-semibold text-brand-700 hover:text-brand-800"
                  >
                    View order details
                  </Link>
                </article>
              </li>
            ))}
          </ul>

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
  );
}
