import { useState } from "react";
import { Link, useParams, useSearchParams } from "react-router-dom";

import {
  createAdminInventoryAdjustment,
  updateAdminInventory,
} from "../api/inventory";
import { useAuth } from "../auth/useAuth";
import { formatRecordCount, formatTimestamp } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { AdjustmentForm } from "../components/inventory/AdjustmentForm";
import { LowStockBadge } from "../components/inventory/LowStockBadge";
import { ThresholdForm } from "../components/inventory/ThresholdForm";
import { useAdminProduct } from "../hooks/useAdminProduct";
import { useInventoryAdjustments } from "../hooks/useInventoryAdjustments";
import { useInventoryItem } from "../hooks/useInventoryItem";
import { formatAdjustmentDelta, formatQuantity } from "../inventory/format";
import { parseInventoryAdjustmentSearchParams } from "../inventory/inventoryQuery";
import {
  buildAdjustmentInput,
  buildThresholdInput,
  type AdjustmentFormValues,
  type ThresholdFormValues,
} from "../inventory/inventoryValidation";

export function InventoryDetailPage() {
  const params = useParams();
  const [searchParams, setSearchParams] = useSearchParams();
  const { hasPermission } = useAuth();
  const rawId = params.productId;
  const productId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state: inventoryState, retry: retryInventory } = useInventoryItem(productId);
  const canViewProducts = hasPermission("manage_products");
  const { state: productState } = useAdminProduct(
    canViewProducts ? productId : null,
  );
  const adjustmentParams = parseInventoryAdjustmentSearchParams(searchParams);
  const { state: adjustmentsState, reload: reloadAdjustments } = useInventoryAdjustments(
    productId,
    adjustmentParams,
  );
  const [notice, setNotice] = useState<string | null>(null);

  const handleThresholdSubmit = async (values: ThresholdFormValues): Promise<void> => {
    if (productId === null) {
      return;
    }
    await updateAdminInventory(productId, buildThresholdInput(values));
    setNotice("Low-stock threshold updated.");
    retryInventory();
  };

  const handleAdjustmentSubmit = async (values: AdjustmentFormValues): Promise<void> => {
    if (productId === null) {
      return;
    }
    await createAdminInventoryAdjustment(productId, buildAdjustmentInput(values));
    setNotice("Stock adjusted.");
    retryInventory();
    if (adjustmentParams.page > 1) {
      const next = new URLSearchParams(searchParams);
      next.delete("page");
      setSearchParams(next, { replace: true });
    } else {
      reloadAdjustments();
    }
  };

  const handleAdjustmentPageChange = (nextPage: number): void => {
    const next = new URLSearchParams(searchParams);
    if (nextPage <= 1) {
      next.delete("page");
    } else {
      next.set("page", String(nextPage));
    }
    setSearchParams(next, { replace: true });
  };

  const invalidItem = productId === null || inventoryState.status === "not_found";
  const inventoryError = inventoryState.status === "error" ? inventoryState.message : null;
  const loading = !invalidItem && inventoryError === null && inventoryState.status === "loading";
  const item = inventoryState.status === "success" ? inventoryState.item : null;
  const product = productState.status === "success" ? productState.product : null;
  const productLabel =
    product?.name ??
    (productId === null ? "Inventory item" : `Product #${String(productId)}`);

  const totalAdjustments =
    adjustmentsState.status === "success"
      ? (adjustmentsState.pagination?.total_items ?? adjustmentsState.adjustments.length)
      : 0;
  const totalAdjustmentPages =
    adjustmentsState.status === "success"
      ? (adjustmentsState.pagination?.total_pages ?? 0)
      : 0;

  return (
    <section className="space-y-6">
      <header className="flex flex-wrap items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">
            Inventory
          </p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">
            Inventory details
          </h1>
          <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
            Review stock levels, update the low-stock threshold, and record stock adjustments for
            this product.
          </p>
        </div>
        <Link
          to="/inventory"
          className="inline-flex items-center rounded-lg border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
        >
          Back to inventory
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

      {invalidItem && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h2 className="text-xl font-bold tracking-tight text-slate-900">
            Inventory item not found
          </h2>
          <p className="mt-2 text-sm text-slate-600">
            This product does not exist or has no inventory record.
          </p>
          <Link
            to="/inventory"
            className="mt-5 inline-flex rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Back to inventory
          </Link>
        </div>
      )}

      {inventoryError !== null && (
        <div
          role="alert"
          className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
        >
          <p>{inventoryError}</p>
          <div className="mt-3 flex flex-wrap gap-3">
            <button
              type="button"
              onClick={retryInventory}
              className="inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
            <Link
              to="/inventory"
              className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
            >
              Back to inventory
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
          Loading inventory...
        </div>
      )}

      {item !== null && (
        <>
          <section
            aria-labelledby="inventory-product-heading"
            className="flex flex-wrap items-center justify-between gap-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
          >
            <div>
              <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">
                Product
              </p>
              <h2 id="inventory-product-heading" className="mt-1 text-lg font-semibold text-slate-900">
                {productLabel}
              </h2>
              <p className="mt-1 text-sm text-slate-500">
                {product === null
                  ? `Product #${String(item.product_id)}`
                  : `SKU: ${product.sku} · ${product.slug}`}
              </p>
            </div>
            {product !== null && canViewProducts && (
              <Link
                to={`/products/${String(item.product_id)}/edit`}
                className="inline-flex items-center rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
              >
                Edit product
              </Link>
            )}
          </section>

          <section
            aria-labelledby="inventory-summary-heading"
            className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
          >
            <h2 id="inventory-summary-heading" className="sr-only">
              Inventory summary
            </h2>
            <dl className="grid gap-4 sm:grid-cols-2 xl:grid-cols-5">
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  On hand
                </dt>
                <dd className="mt-1 text-xl font-semibold text-slate-900">
                  {formatQuantity(item.quantity_on_hand)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Reserved
                </dt>
                <dd className="mt-1 text-xl font-semibold text-slate-900">
                  {formatQuantity(item.quantity_reserved)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Available
                </dt>
                <dd className="mt-1 text-xl font-semibold text-slate-900">
                  {formatQuantity(item.quantity_available)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Low-stock threshold
                </dt>
                <dd className="mt-1 text-xl font-semibold text-slate-900">
                  {formatQuantity(item.low_stock_threshold)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Stock status
                </dt>
                <dd className="mt-2">
                  <LowStockBadge isLowStock={item.is_low_stock} />
                </dd>
              </div>
            </dl>
          </section>

          <div className="grid gap-6 lg:grid-cols-2">
            <ThresholdForm
              key={`${String(item.id)}:${String(item.low_stock_threshold)}`}
              initialThreshold={item.low_stock_threshold}
              onSubmit={handleThresholdSubmit}
            />
            <AdjustmentForm
              key={`${String(item.id)}:${String(item.quantity_on_hand)}`}
              onSubmit={handleAdjustmentSubmit}
            />
          </div>

          <section aria-labelledby="inventory-history-heading" className="space-y-4">
            <div className="flex flex-wrap items-center justify-between gap-3">
              <div>
                <h2
                  id="inventory-history-heading"
                  className="text-xl font-bold tracking-tight text-slate-900"
                >
                  Stock history
                </h2>
                <p aria-live="polite" className="mt-1 text-sm font-medium text-slate-600">
                  {adjustmentsState.status === "success"
                    ? formatRecordCount(totalAdjustments, "adjustment", "adjustments")
                    : adjustmentsState.status === "loading"
                      ? "Loading stock history..."
                      : "Stock history unavailable"}
                </p>
              </div>
            </div>

            {adjustmentsState.status === "loading" && (
              <div role="status" aria-live="polite" className="space-y-3">
                {[0, 1].map((row) => (
                  <div
                    key={row}
                    className="h-16 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
                  />
                ))}
              </div>
            )}

            {adjustmentsState.status === "error" && (
              <div
                role="alert"
                className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
              >
                <p>{adjustmentsState.message}</p>
                <button
                  type="button"
                  onClick={reloadAdjustments}
                  className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
                >
                  Try again
                </button>
              </div>
            )}

            {adjustmentsState.status === "success" &&
              adjustmentsState.adjustments.length === 0 && (
                <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
                  {adjustmentParams.page > 1 && totalAdjustmentPages > 0 ? (
                    <>
                      <h3 className="text-lg font-semibold text-slate-900">
                        This page has no stock adjustments
                      </h3>
                      <p className="mt-2 text-sm text-slate-600">
                        The stock history has fewer pages than the one requested.
                      </p>
                      <button
                        type="button"
                        onClick={() => {
                          handleAdjustmentPageChange(1);
                        }}
                        className="mt-4 inline-flex rounded-lg bg-brand-600 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
                      >
                        Return to first page
                      </button>
                    </>
                  ) : (
                    <>
                      <h3 className="text-lg font-semibold text-slate-900">
                        No stock adjustments yet
                      </h3>
                      <p className="mt-2 text-sm text-slate-600">
                        Recorded stock changes will appear here.
                      </p>
                    </>
                  )}
                </div>
              )}

            {adjustmentsState.status === "success" &&
              adjustmentsState.adjustments.length > 0 && (
                <>
                  <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
                    <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                      <caption className="sr-only">Stock adjustment history</caption>
                      <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                        <tr>
                          <th scope="col" className="px-4 py-3">
                            Date
                          </th>
                          <th scope="col" className="px-4 py-3 text-right">
                            Change
                          </th>
                          <th scope="col" className="px-4 py-3 text-right">
                            Before
                          </th>
                          <th scope="col" className="px-4 py-3 text-right">
                            After
                          </th>
                          <th scope="col" className="px-4 py-3">
                            Reason
                          </th>
                        </tr>
                      </thead>
                      <tbody className="divide-y divide-slate-100">
                        {adjustmentsState.adjustments.map((adjustment) => (
                          <tr key={adjustment.id} className="align-middle">
                            <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                              {formatTimestamp(adjustment.created_at)}
                            </td>
                            <td
                              className={`px-4 py-3 text-right font-semibold whitespace-nowrap ${
                                adjustment.delta > 0 ? "text-emerald-700" : "text-rose-700"
                              }`}
                            >
                              {formatAdjustmentDelta(adjustment.delta)}
                            </td>
                            <td className="px-4 py-3 text-right whitespace-nowrap text-slate-600">
                              {formatQuantity(adjustment.quantity_before)}
                            </td>
                            <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                              {formatQuantity(adjustment.quantity_after)}
                            </td>
                            <td className="px-4 py-3 text-slate-600">
                              {adjustment.reason ?? "No reason recorded"}
                            </td>
                          </tr>
                        ))}
                      </tbody>
                    </table>
                  </div>

                  {totalAdjustmentPages > 1 && (
                    <nav
                      aria-label="Stock history pagination"
                      className="flex flex-wrap items-center justify-between gap-3 rounded-2xl border border-slate-200 bg-white px-4 py-3 shadow-sm"
                    >
                      <button
                        type="button"
                        disabled={adjustmentParams.page <= 1}
                        onClick={() => {
                          handleAdjustmentPageChange(adjustmentParams.page - 1);
                        }}
                        className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                      >
                        Previous
                      </button>
                      <p className="text-sm text-slate-600">
                        Page {adjustmentParams.page} of {totalAdjustmentPages}
                      </p>
                      <button
                        type="button"
                        disabled={adjustmentParams.page >= totalAdjustmentPages}
                        onClick={() => {
                          handleAdjustmentPageChange(adjustmentParams.page + 1);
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
        </>
      )}
    </section>
  );
}
