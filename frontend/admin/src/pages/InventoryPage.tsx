import { useState, type FormEvent } from "react";
import { Link, useSearchParams } from "react-router-dom";

import type { InventorySortField, Product, SortOrder } from "../api/types";
import { useAuth } from "../auth/useAuth";
import { formatRecordCount, formatTimestamp } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { LowStockBadge } from "../components/inventory/LowStockBadge";
import { useAdminInventory } from "../hooks/useAdminInventory";
import { useAllAdminProducts } from "../hooks/useAllAdminProducts";
import { formatQuantity } from "../inventory/format";
import {
  adminInventorySortOptions,
  hasActiveAdminInventoryFilters,
  inventorySortOptionValue,
  parseAdminInventorySearchParams,
  parseInventorySortOption,
} from "../inventory/inventoryQuery";

interface InventoryFilterValues {
  productId: number | undefined;
  lowStock: boolean | undefined;
}

interface InventoryFilterFormProps {
  initialProductId: number | undefined;
  initialLowStock: boolean | undefined;
  hasActiveFilters: boolean;
  onApplyFilters: (values: InventoryFilterValues) => void;
  onClearAll: () => void;
}

function InventoryFilterForm({
  initialProductId,
  initialLowStock,
  hasActiveFilters,
  onApplyFilters,
  onClearAll,
}: InventoryFilterFormProps) {
  const [productIdValue, setProductIdValue] = useState(
    initialProductId === undefined ? "" : String(initialProductId),
  );
  const [lowStockValue, setLowStockValue] = useState(
    initialLowStock === undefined ? "" : initialLowStock ? "true" : "false",
  );
  const [productIdError, setProductIdError] = useState<string | null>(null);

  const handleSubmit = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    const trimmedProductId = productIdValue.trim();
    if (trimmedProductId.length > 0 && parsePositiveInteger(trimmedProductId) === undefined) {
      setProductIdError("Enter a positive whole product ID.");
      return;
    }
    setProductIdError(null);
    onApplyFilters({
      productId: parsePositiveInteger(trimmedProductId === "" ? null : trimmedProductId),
      lowStock: lowStockValue === "" ? undefined : lowStockValue === "true",
    });
  };

  return (
    <form
      aria-label="Inventory filters"
      onSubmit={handleSubmit}
      noValidate
      className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
    >
      <div>
        <h2 className="text-base font-semibold text-slate-900">Filters</h2>
        <p className="mt-1 text-sm text-slate-500">
          Narrow inventory by product ID and stock status.
        </p>
      </div>

      <div className="grid gap-4 md:grid-cols-3">
        <div className="space-y-1.5">
          <label
            htmlFor="admin-inventory-product-id"
            className="block text-sm font-medium text-slate-800"
          >
            Product ID
          </label>
          <input
            id="admin-inventory-product-id"
            name="admin-inventory-product-id"
            type="text"
            inputMode="numeric"
            value={productIdValue}
            onChange={(event) => {
              setProductIdValue(event.target.value);
              setProductIdError(null);
            }}
            maxLength={16}
            placeholder="Any product"
            aria-invalid={productIdError !== null}
            aria-describedby={
              productIdError === null ? undefined : "admin-inventory-product-id-error"
            }
            className={`block w-full rounded-xl border px-3.5 py-2.5 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none ${
              productIdError === null
                ? "border-slate-300 bg-white"
                : "border-rose-500 bg-rose-50/40"
            }`}
          />
          {productIdError !== null && (
            <p id="admin-inventory-product-id-error" className="text-xs text-rose-700">
              {productIdError}
            </p>
          )}
        </div>

        <div className="space-y-1.5">
          <label
            htmlFor="admin-inventory-low-stock"
            className="block text-sm font-medium text-slate-800"
          >
            Stock status
          </label>
          <select
            id="admin-inventory-low-stock"
            name="admin-inventory-low-stock"
            value={lowStockValue}
            onChange={(event) => {
              setLowStockValue(event.target.value);
            }}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          >
            <option value="">All stock levels</option>
            <option value="true">Low stock</option>
            <option value="false">Healthy</option>
          </select>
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

interface InventorySortSelectProps {
  sortBy: InventorySortField;
  sortOrder: SortOrder;
  onChange: (sortBy: InventorySortField, sortOrder: SortOrder) => void;
}

function InventorySortSelect({ sortBy, sortOrder, onChange }: InventorySortSelectProps) {
  return (
    <div className="flex items-center gap-2">
      <label htmlFor="admin-inventory-sort" className="text-sm font-medium text-slate-700">
        Sort by
      </label>
      <select
        id="admin-inventory-sort"
        value={inventorySortOptionValue(sortBy, sortOrder)}
        onChange={(event) => {
          const parsed = parseInventorySortOption(event.target.value);
          onChange(parsed.sortBy, parsed.sortOrder);
        }}
        className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
      >
        {adminInventorySortOptions.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function InventoryPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const { hasPermission } = useAuth();
  const query = parseAdminInventorySearchParams(searchParams);
  const { state: inventoryState, reload: reloadInventory } = useAdminInventory(query);
  const { state: productsState } = useAllAdminProducts(hasPermission("manage_products"));

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleApplyFilters = (values: InventoryFilterValues): void => {
    updateSearchParams((params) => {
      if (values.productId === undefined) {
        params.delete("product_id");
      } else {
        params.set("product_id", String(values.productId));
      }
      if (values.lowStock === undefined) {
        params.delete("low_stock");
      } else {
        params.set("low_stock", String(values.lowStock));
      }
    });
  };

  const handleSortChange = (sortBy: InventorySortField, sortOrder: SortOrder): void => {
    updateSearchParams((params) => {
      if (sortBy === "updated_at" && sortOrder === "desc") {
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

  const productLookup = new Map<number, Product>();
  if (productsState.status === "success") {
    for (const product of productsState.products) {
      productLookup.set(product.id, product);
    }
  }

  const productLabelFor = (productId: number): string => {
    const product = productLookup.get(productId);
    return product === undefined ? `Product #${String(productId)}` : product.name;
  };

  const hasActiveFilters = hasActiveAdminInventoryFilters(query);
  const filterKey = `${query.productId ?? ""}|${query.lowStock === undefined ? "" : String(query.lowStock)}`;
  const totalItems =
    inventoryState.status === "success"
      ? (inventoryState.pagination?.total_items ?? inventoryState.items.length)
      : 0;
  const totalPages =
    inventoryState.status === "success" ? (inventoryState.pagination?.total_pages ?? 0) : 0;

  return (
    <section className="space-y-6">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Operations</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Inventory</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Monitor stock levels, identify low-stock products, and review adjustment history.
        </p>
      </header>

      <InventoryFilterForm
        key={filterKey}
        initialProductId={query.productId}
        initialLowStock={query.lowStock}
        hasActiveFilters={hasActiveFilters}
        onApplyFilters={handleApplyFilters}
        onClearAll={handleClearAll}
      />

      <section aria-labelledby="admin-inventory-results-heading" className="space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 id="admin-inventory-results-heading" className="sr-only">
              Inventory results
            </h2>
            <p aria-live="polite" className="text-sm font-medium text-slate-600">
              {inventoryState.status === "success"
                ? formatRecordCount(totalItems, "inventory item", "inventory items")
                : inventoryState.status === "loading"
                  ? "Loading inventory..."
                  : "Inventory unavailable"}
            </p>
          </div>
          <InventorySortSelect
            sortBy={query.sortBy}
            sortOrder={query.sortOrder}
            onChange={handleSortChange}
          />
        </div>

        {inventoryState.status === "loading" && (
          <div role="status" aria-live="polite" className="space-y-3">
            {[0, 1, 2].map((item) => (
              <div
                key={item}
                className="h-20 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
              />
            ))}
          </div>
        )}

        {inventoryState.status === "error" && (
          <div
            role="alert"
            className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
          >
            <p>{inventoryState.message}</p>
            <button
              type="button"
              onClick={reloadInventory}
              className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
          </div>
        )}

        {inventoryState.status === "success" && inventoryState.items.length === 0 && (
          <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
            {query.page > 1 && totalPages > 0 ? (
              <>
                <h2 className="text-lg font-semibold text-slate-900">
                  This page has no inventory items
                </h2>
                <p className="mt-2 text-sm text-slate-600">
                  The inventory list has fewer pages than the one requested.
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
                <h2 className="text-lg font-semibold text-slate-900">No inventory items found</h2>
                <p className="mt-2 text-sm text-slate-600">
                  {hasActiveFilters
                    ? "Try a different product ID or adjust the stock status filter."
                    : "Inventory records are created automatically for catalog products."}
                </p>
              </>
            )}
          </div>
        )}

        {inventoryState.status === "success" && inventoryState.items.length > 0 && (
          <>
            <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
              <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                <caption className="sr-only">Administrative inventory list</caption>
                <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                  <tr>
                    <th scope="col" className="px-4 py-3">
                      Product
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      On hand
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Reserved
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Available
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Threshold
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Stock status
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Updated
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Actions
                    </th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100">
                  {inventoryState.items.map((item) => {
                    const product = productLookup.get(item.product_id);
                    const productLabel = productLabelFor(item.product_id);
                    return (
                      <tr key={item.id} className="align-middle">
                        <td className="px-4 py-3">
                          <p className="font-semibold text-slate-900">{productLabel}</p>
                          <p className="text-xs text-slate-500">
                            {product === undefined
                              ? `Inventory record #${String(item.id)}`
                              : `SKU: ${product.sku}`}
                          </p>
                        </td>
                        <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                          {formatQuantity(item.quantity_on_hand)}
                        </td>
                        <td className="px-4 py-3 text-right whitespace-nowrap text-slate-600">
                          {formatQuantity(item.quantity_reserved)}
                        </td>
                        <td className="px-4 py-3 text-right whitespace-nowrap text-slate-900">
                          {formatQuantity(item.quantity_available)}
                        </td>
                        <td className="px-4 py-3 text-right whitespace-nowrap text-slate-600">
                          {formatQuantity(item.low_stock_threshold)}
                        </td>
                        <td className="px-4 py-3">
                          <LowStockBadge isLowStock={item.is_low_stock} />
                        </td>
                        <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                          {formatTimestamp(item.updated_at)}
                        </td>
                        <td className="px-4 py-3 text-right">
                          <Link
                            to={`/inventory/${String(item.product_id)}`}
                            aria-label={`Manage inventory for ${productLabel}`}
                            className="inline-flex rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
                          >
                            Manage stock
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
                aria-label="Inventory pagination"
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
