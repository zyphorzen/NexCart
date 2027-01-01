import { useState, type FormEvent } from "react";
import { Link, useLocation, useSearchParams } from "react-router-dom";

import { ApiError } from "../api/errors";
import { deleteAdminProduct } from "../api/products";
import type { ProductSortField, SortOrder } from "../api/types";
import { formatPrice, formatRecordCount, formatTimestamp } from "../catalog/format";
import { noticeFromLocationState } from "../catalog/notice";
import {
  adminProductSortOptions,
  hasActiveAdminProductFilters,
  isValidPriceAmount,
  parseAdminProductSearchParams,
  parsePositiveInteger,
  parseSortOption,
  priceToCents,
  sortOptionValue,
} from "../catalog/productQuery";
import { CatalogTabs } from "../components/catalog/CatalogTabs";
import { StatusBadge } from "../components/catalog/StatusBadge";
import type { AllCategoriesState } from "../hooks/useAllAdminCategories";
import { useAdminProducts } from "../hooks/useAdminProducts";
import { useAllAdminCategories } from "../hooks/useAllAdminCategories";

interface ProductFilterValues {
  search: string;
  categoryId: number | undefined;
  isActive: boolean | undefined;
  minPrice: string;
  maxPrice: string;
}

interface ProductFilterErrors {
  min_price?: string;
  max_price?: string;
}

interface ProductFilterFormProps {
  initialSearch: string;
  initialCategoryId: number | undefined;
  initialIsActive: boolean | undefined;
  initialMinPrice: string;
  initialMaxPrice: string;
  categoriesState: AllCategoriesState;
  hasActiveFilters: boolean;
  onRetryCategories: () => void;
  onApplyFilters: (values: ProductFilterValues) => void;
  onClearAll: () => void;
}

function ProductFilterForm({
  initialSearch,
  initialCategoryId,
  initialIsActive,
  initialMinPrice,
  initialMaxPrice,
  categoriesState,
  hasActiveFilters,
  onRetryCategories,
  onApplyFilters,
  onClearAll,
}: ProductFilterFormProps) {
  const [searchValue, setSearchValue] = useState(initialSearch);
  const [categoryValue, setCategoryValue] = useState(
    initialCategoryId === undefined ? "" : String(initialCategoryId),
  );
  const [activeValue, setActiveValue] = useState(
    initialIsActive === undefined ? "" : initialIsActive ? "true" : "false",
  );
  const [minPriceValue, setMinPriceValue] = useState(initialMinPrice);
  const [maxPriceValue, setMaxPriceValue] = useState(initialMaxPrice);
  const [errors, setErrors] = useState<ProductFilterErrors>({});

  const clearPriceError = (field: "min_price" | "max_price"): void => {
    setErrors((current) => {
      if (current[field] === undefined) {
        return current;
      }
      const next = { ...current };
      delete next[field];
      return next;
    });
  };

  const handleSubmit = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    const normalizedMin = minPriceValue.trim();
    const normalizedMax = maxPriceValue.trim();
    const nextErrors: ProductFilterErrors = {};

    if (normalizedMin.length > 0 && !isValidPriceAmount(normalizedMin)) {
      nextErrors.min_price = "Enter a non-negative amount with up to two decimals.";
    }
    if (normalizedMax.length > 0 && !isValidPriceAmount(normalizedMax)) {
      nextErrors.max_price = "Enter a non-negative amount with up to two decimals.";
    }
    if (
      nextErrors.min_price === undefined &&
      nextErrors.max_price === undefined &&
      normalizedMin.length > 0 &&
      normalizedMax.length > 0 &&
      priceToCents(normalizedMin) > priceToCents(normalizedMax)
    ) {
      nextErrors.max_price = "Maximum price must be at least the minimum price.";
    }

    setErrors(nextErrors);
    if (Object.keys(nextErrors).length > 0) {
      return;
    }

    onApplyFilters({
      search: searchValue.trim(),
      categoryId: parsePositiveInteger(categoryValue === "" ? null : categoryValue),
      isActive: activeValue === "" ? undefined : activeValue === "true",
      minPrice: normalizedMin,
      maxPrice: normalizedMax,
    });
  };

  return (
    <form
      aria-label="Product filters"
      onSubmit={handleSubmit}
      className="space-y-5 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
    >
      <div>
        <h2 className="text-base font-semibold text-slate-900">Filters</h2>
        <p className="mt-1 text-sm text-slate-500">
          Narrow products by keyword, category, status, and price.
        </p>
      </div>

      <div className="grid gap-4 md:grid-cols-2 xl:grid-cols-4">
        <div className="space-y-1.5">
          <label htmlFor="admin-product-search" className="block text-sm font-medium text-slate-800">
            Search products
          </label>
          <input
            id="admin-product-search"
            type="search"
            value={searchValue}
            onChange={(event) => {
              setSearchValue(event.target.value);
            }}
            maxLength={100}
            placeholder="Name, SKU, slug, or description"
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          />
        </div>

        <div className="space-y-1.5">
          <label htmlFor="admin-product-category" className="block text-sm font-medium text-slate-800">
            Category
          </label>
          <select
            id="admin-product-category"
            value={categoryValue}
            onChange={(event) => {
              setCategoryValue(event.target.value);
            }}
            disabled={categoriesState.status === "loading"}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:cursor-not-allowed disabled:bg-slate-100"
          >
            <option value="">All categories</option>
            {categoriesState.status === "success" &&
              categoriesState.categories.map((category) => (
                <option key={category.id} value={String(category.id)}>
                  {category.name}
                </option>
              ))}
          </select>
          {categoriesState.status === "loading" && (
            <p role="status" className="text-xs text-slate-500">
              Loading categories...
            </p>
          )}
          {categoriesState.status === "error" && (
            <div role="alert" className="space-y-1 text-xs text-rose-700">
              <p>{categoriesState.message}</p>
              <button
                type="button"
                onClick={onRetryCategories}
                className="font-semibold text-rose-800 underline underline-offset-2"
              >
                Try loading categories again
              </button>
            </div>
          )}
        </div>

        <div className="space-y-1.5">
          <label htmlFor="admin-product-status" className="block text-sm font-medium text-slate-800">
            Status
          </label>
          <select
            id="admin-product-status"
            value={activeValue}
            onChange={(event) => {
              setActiveValue(event.target.value);
            }}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          >
            <option value="">All statuses</option>
            <option value="true">Active</option>
            <option value="false">Inactive</option>
          </select>
        </div>

        <div className="space-y-1.5">
          <span className="block text-sm font-medium text-slate-800">Price range</span>
          <div className="grid grid-cols-2 gap-3">
            <div className="space-y-1.5">
              <label htmlFor="admin-product-min-price" className="block text-xs font-medium text-slate-600">
                Minimum
              </label>
              <input
                id="admin-product-min-price"
                type="text"
                inputMode="decimal"
                value={minPriceValue}
                onChange={(event) => {
                  setMinPriceValue(event.target.value);
                  clearPriceError("min_price");
                }}
                placeholder="0.00"
                aria-invalid={errors.min_price !== undefined}
                aria-describedby={
                  errors.min_price === undefined ? undefined : "admin-product-min-price-error"
                }
                className={`block w-full rounded-xl border px-3 py-2 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none ${
                  errors.min_price === undefined
                    ? "border-slate-300 bg-white"
                    : "border-rose-500 bg-rose-50/40"
                }`}
              />
            </div>
            <div className="space-y-1.5">
              <label htmlFor="admin-product-max-price" className="block text-xs font-medium text-slate-600">
                Maximum
              </label>
              <input
                id="admin-product-max-price"
                type="text"
                inputMode="decimal"
                value={maxPriceValue}
                onChange={(event) => {
                  setMaxPriceValue(event.target.value);
                  clearPriceError("max_price");
                }}
                placeholder="Any"
                aria-invalid={errors.max_price !== undefined}
                aria-describedby={
                  errors.max_price === undefined ? undefined : "admin-product-max-price-error"
                }
                className={`block w-full rounded-xl border px-3 py-2 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none ${
                  errors.max_price === undefined
                    ? "border-slate-300 bg-white"
                    : "border-rose-500 bg-rose-50/40"
                }`}
              />
            </div>
          </div>
          {errors.min_price !== undefined && (
            <p id="admin-product-min-price-error" className="text-xs text-rose-700">
              {errors.min_price}
            </p>
          )}
          {errors.max_price !== undefined && (
            <p id="admin-product-max-price-error" className="text-xs text-rose-700">
              {errors.max_price}
            </p>
          )}
        </div>
      </div>

      <div className="flex flex-wrap gap-3">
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
    </form>
  );
}

interface SortSelectProps {
  sortBy: ProductSortField;
  sortOrder: SortOrder;
  onChange: (sortBy: ProductSortField, sortOrder: SortOrder) => void;
}

function SortSelect({ sortBy, sortOrder, onChange }: SortSelectProps) {
  return (
    <div className="flex items-center gap-2">
      <label htmlFor="admin-product-sort" className="text-sm font-medium text-slate-700">
        Sort by
      </label>
      <select
        id="admin-product-sort"
        value={sortOptionValue(sortBy, sortOrder)}
        onChange={(event) => {
          const parsed = parseSortOption(event.target.value);
          onChange(parsed.sortBy, parsed.sortOrder);
        }}
        className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
      >
        {adminProductSortOptions.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function ProductsPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const location = useLocation();
  const query = parseAdminProductSearchParams(searchParams);
  const { state: productsState, reload: reloadProducts } = useAdminProducts(query);
  const { state: categoriesState, retry: retryCategories } = useAllAdminCategories();
  const [notice, setNotice] = useState<string | null>(() =>
    noticeFromLocationState(location.state),
  );
  const [actionError, setActionError] = useState<string | null>(null);
  const [confirmingId, setConfirmingId] = useState<number | null>(null);
  const [deletingId, setDeletingId] = useState<number | null>(null);

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleApplyFilters = (values: ProductFilterValues): void => {
    updateSearchParams((params) => {
      if (values.search.length > 0) {
        params.set("search", values.search);
      } else {
        params.delete("search");
      }
      if (values.categoryId === undefined) {
        params.delete("category_id");
      } else {
        params.set("category_id", String(values.categoryId));
      }
      if (values.isActive === undefined) {
        params.delete("is_active");
      } else {
        params.set("is_active", String(values.isActive));
      }
      if (values.minPrice.length > 0) {
        params.set("min_price", values.minPrice);
      } else {
        params.delete("min_price");
      }
      if (values.maxPrice.length > 0) {
        params.set("max_price", values.maxPrice);
      } else {
        params.delete("max_price");
      }
    });
  };

  const handleSortChange = (sortBy: ProductSortField, sortOrder: SortOrder): void => {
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

  const handleDelete = async (productId: number): Promise<void> => {
    setActionError(null);
    setDeletingId(productId);
    try {
      await deleteAdminProduct(productId);
      setConfirmingId(null);
      setNotice("Product deleted.");
      reloadProducts();
    } catch (caught: unknown) {
      setActionError(
        caught instanceof ApiError
          ? caught.message
          : "Unable to delete this product. Please try again.",
      );
    } finally {
      setDeletingId(null);
    }
  };

  const categoryNames = new Map<number, string>();
  if (categoriesState.status === "success") {
    for (const category of categoriesState.categories) {
      categoryNames.set(category.id, category.name);
    }
  }

  const hasActiveFilters = hasActiveAdminProductFilters(query);
  const filterKey = `${query.search ?? ""}|${query.categoryId ?? ""}|${query.isActive === undefined ? "" : String(query.isActive)}|${query.minPrice ?? ""}|${query.maxPrice ?? ""}`;
  const totalItems =
    productsState.status === "success"
      ? (productsState.pagination?.total_items ?? productsState.products.length)
      : 0;
  const totalPages =
    productsState.status === "success" ? (productsState.pagination?.total_pages ?? 0) : 0;

  return (
    <section className="space-y-6">
      <header className="flex flex-wrap items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Catalog</p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Products</h1>
          <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
            Manage the product catalog, pricing, visibility, and product imagery.
          </p>
        </div>
        <Link
          to="/products/new"
          className="inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
        >
          New product
        </Link>
      </header>

      <CatalogTabs />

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

      <ProductFilterForm
        key={filterKey}
        initialSearch={query.search ?? ""}
        initialCategoryId={query.categoryId}
        initialIsActive={query.isActive}
        initialMinPrice={query.minPrice ?? ""}
        initialMaxPrice={query.maxPrice ?? ""}
        categoriesState={categoriesState}
        hasActiveFilters={hasActiveFilters}
        onRetryCategories={retryCategories}
        onApplyFilters={handleApplyFilters}
        onClearAll={handleClearAll}
      />

      <section aria-labelledby="admin-product-results-heading" className="space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 id="admin-product-results-heading" className="sr-only">
              Product results
            </h2>
            <p aria-live="polite" className="text-sm font-medium text-slate-600">
              {productsState.status === "success"
                ? formatRecordCount(totalItems, "product", "products")
                : productsState.status === "loading"
                  ? "Loading products..."
                  : "Products unavailable"}
            </p>
          </div>
          <SortSelect
            sortBy={query.sortBy}
            sortOrder={query.sortOrder}
            onChange={handleSortChange}
          />
        </div>

        {productsState.status === "loading" && (
          <div role="status" aria-live="polite" className="space-y-3">
            {[0, 1, 2].map((item) => (
              <div
                key={item}
                className="h-20 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
              />
            ))}
          </div>
        )}

        {productsState.status === "error" && (
          <div
            role="alert"
            className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
          >
            <p>{productsState.message}</p>
            <button
              type="button"
              onClick={reloadProducts}
              className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
          </div>
        )}

        {productsState.status === "success" && productsState.products.length === 0 && (
          <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
            {query.page > 1 && totalPages > 0 ? (
              <>
                <h2 className="text-lg font-semibold text-slate-900">This page has no products</h2>
                <p className="mt-2 text-sm text-slate-600">
                  The catalog has fewer pages than the one requested.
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
                <h2 className="text-lg font-semibold text-slate-900">No products found</h2>
                <p className="mt-2 text-sm text-slate-600">
                  {hasActiveFilters
                    ? "Try a different search term or adjust your filters."
                    : "Create the first product to start building the catalog."}
                </p>
              </>
            )}
          </div>
        )}

        {productsState.status === "success" && productsState.products.length > 0 && (
          <>
            <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
              <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                <caption className="sr-only">Administrative product list</caption>
                <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                  <tr>
                    <th scope="col" className="px-4 py-3">
                      Product
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Category
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Price
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Status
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
                  {productsState.products.map((product) => {
                    const thumbnail = product.images[0];
                    const isConfirming = confirmingId === product.id;
                    const isDeleting = deletingId === product.id;
                    return (
                      <tr key={product.id} className="align-middle">
                        <td className="px-4 py-3">
                          <div className="flex items-center gap-3">
                            {thumbnail === undefined ? (
                              <div className="flex size-12 shrink-0 items-center justify-center rounded-lg border border-slate-200 bg-slate-100 text-[10px] font-medium text-slate-400">
                                No image
                              </div>
                            ) : (
                              <img
                                src={thumbnail.url}
                                alt=""
                                className="size-12 shrink-0 rounded-lg border border-slate-200 bg-slate-100 object-cover"
                              />
                            )}
                            <div className="min-w-0">
                              <p className="font-semibold text-slate-900">{product.name}</p>
                              <p className="text-xs text-slate-500">SKU: {product.sku}</p>
                              <p className="text-xs text-slate-400">{product.slug}</p>
                            </div>
                          </div>
                        </td>
                        <td className="px-4 py-3 text-slate-600">
                          {categoryNames.get(product.category_id) ??
                            `Category #${String(product.category_id)}`}
                        </td>
                        <td className="px-4 py-3 font-medium whitespace-nowrap text-slate-900">
                          {formatPrice(product.price)}
                        </td>
                        <td className="px-4 py-3">
                          <StatusBadge active={product.is_active} />
                        </td>
                        <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                          {formatTimestamp(product.updated_at)}
                        </td>
                        <td className="px-4 py-3">
                          <div className="flex flex-wrap items-center justify-end gap-2">
                            <Link
                              to={`/products/${product.id}/edit`}
                              aria-label={`Edit ${product.name}`}
                              className="rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
                            >
                              Edit
                            </Link>
                            {isConfirming ? (
                              <>
                                <button
                                  type="button"
                                  disabled={isDeleting}
                                  onClick={() => {
                                    void handleDelete(product.id);
                                  }}
                                  aria-label={`Confirm delete ${product.name}`}
                                  className="rounded-lg bg-rose-700 px-3 py-1.5 text-xs font-semibold text-white transition-colors hover:bg-rose-800 disabled:cursor-not-allowed disabled:opacity-60"
                                >
                                  {isDeleting ? "Deleting..." : "Confirm delete"}
                                </button>
                                <button
                                  type="button"
                                  disabled={isDeleting}
                                  onClick={() => {
                                    setConfirmingId(null);
                                  }}
                                  className="rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
                                >
                                  Cancel
                                </button>
                              </>
                            ) : (
                              <button
                                type="button"
                                onClick={() => {
                                  setActionError(null);
                                  setConfirmingId(product.id);
                                }}
                                aria-label={`Delete ${product.name}`}
                                className="rounded-lg border border-rose-300 bg-white px-3 py-1.5 text-xs font-medium text-rose-700 transition-colors hover:border-rose-400 hover:bg-rose-50"
                              >
                                Delete
                              </button>
                            )}
                          </div>
                        </td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>

            {totalPages > 1 && (
              <nav
                aria-label="Product pagination"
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
