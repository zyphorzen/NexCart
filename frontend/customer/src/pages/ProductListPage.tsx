import { useState, type FormEvent } from "react";
import { useSearchParams } from "react-router-dom";

import type { ProductSortField, SortOrder } from "../api/types";
import { formatProductCount } from "../catalog/format";
import {
  hasActiveProductFilters,
  isValidPriceAmount,
  parsePositiveInteger,
  parseProductSearchParams,
  parseSortOption,
  priceToCents,
  productSortOptions,
  sortOptionValue,
} from "../catalog/productQuery";
import { ProductGrid } from "../components/catalog/ProductGrid";
import { useCategories, type CategoriesState } from "../hooks/useCategories";
import { useProducts } from "../hooks/useProducts";

interface TextFilterValues {
  search: string;
  minPrice: string;
  maxPrice: string;
}

interface PriceFilterErrors {
  min_price?: string;
  max_price?: string;
}

interface ProductFilterFormProps {
  initialSearch: string;
  initialMinPrice: string;
  initialMaxPrice: string;
  categoryId: number | undefined;
  categoriesState: CategoriesState;
  hasActiveFilters: boolean;
  onRetryCategories: () => void;
  onApplyTextFilters: (values: TextFilterValues) => void;
  onCategoryChange: (categoryId: number | undefined) => void;
  onClearAll: () => void;
}

function ProductFilterForm({
  initialSearch,
  initialMinPrice,
  initialMaxPrice,
  categoryId,
  categoriesState,
  hasActiveFilters,
  onRetryCategories,
  onApplyTextFilters,
  onCategoryChange,
  onClearAll,
}: ProductFilterFormProps) {
  const [searchValue, setSearchValue] = useState(initialSearch);
  const [minPriceValue, setMinPriceValue] = useState(initialMinPrice);
  const [maxPriceValue, setMaxPriceValue] = useState(initialMaxPrice);
  const [errors, setErrors] = useState<PriceFilterErrors>({});

  const handleSubmit = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    const normalizedSearch = searchValue.trim();
    const normalizedMin = minPriceValue.trim();
    const normalizedMax = maxPriceValue.trim();
    const nextErrors: PriceFilterErrors = {};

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
    onApplyTextFilters({
      search: normalizedSearch,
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
        <p className="mt-1 text-sm text-slate-500">Narrow the catalog by keyword, category, and price.</p>
      </div>

      <div className="space-y-1.5">
        <label htmlFor="filter-search" className="block text-sm font-medium text-slate-800">
          Search products
        </label>
        <input
          id="filter-search"
          type="search"
          value={searchValue}
          onChange={(event) => {
            setSearchValue(event.target.value);
          }}
          maxLength={100}
          placeholder="Name, SKU, or description"
          className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
        />
      </div>

      <div className="space-y-1.5">
        <label htmlFor="filter-category" className="block text-sm font-medium text-slate-800">
          Category
        </label>
        <select
          id="filter-category"
          value={categoryId === undefined ? "" : String(categoryId)}
          onChange={(event) => {
            onCategoryChange(parsePositiveInteger(event.target.value === "" ? null : event.target.value));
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

      <fieldset className="space-y-3">
        <legend className="text-sm font-medium text-slate-800">Price range</legend>
        <div className="grid grid-cols-2 gap-3">
          <div className="space-y-1.5">
            <label htmlFor="filter-min-price" className="block text-xs font-medium text-slate-600">
              Minimum
            </label>
            <input
              id="filter-min-price"
              type="text"
              inputMode="decimal"
              value={minPriceValue}
              onChange={(event) => {
                setMinPriceValue(event.target.value);
                setErrors((current) => {
                  if (current.min_price === undefined) {
                    return current;
                  }
                  const next = { ...current };
                  delete next.min_price;
                  return next;
                });
              }}
              placeholder="0.00"
              aria-invalid={errors.min_price !== undefined}
              aria-describedby={errors.min_price === undefined ? undefined : "filter-min-price-error"}
              className={`block w-full rounded-xl border px-3 py-2 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none ${
                errors.min_price === undefined ? "border-slate-300 bg-white" : "border-rose-500 bg-rose-50/40"
              }`}
            />
          </div>
          <div className="space-y-1.5">
            <label htmlFor="filter-max-price" className="block text-xs font-medium text-slate-600">
              Maximum
            </label>
            <input
              id="filter-max-price"
              type="text"
              inputMode="decimal"
              value={maxPriceValue}
              onChange={(event) => {
                setMaxPriceValue(event.target.value);
                setErrors((current) => {
                  if (current.max_price === undefined) {
                    return current;
                  }
                  const next = { ...current };
                  delete next.max_price;
                  return next;
                });
              }}
              placeholder="Any"
              aria-invalid={errors.max_price !== undefined}
              aria-describedby={errors.max_price === undefined ? undefined : "filter-max-price-error"}
              className={`block w-full rounded-xl border px-3 py-2 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none ${
                errors.max_price === undefined ? "border-slate-300 bg-white" : "border-rose-500 bg-rose-50/40"
              }`}
            />
          </div>
        </div>
        {errors.min_price !== undefined && (
          <p id="filter-min-price-error" className="text-xs text-rose-700">
            {errors.min_price}
          </p>
        )}
        {errors.max_price !== undefined && (
          <p id="filter-max-price-error" className="text-xs text-rose-700">
            {errors.max_price}
          </p>
        )}
      </fieldset>

      <div className="flex flex-col gap-2">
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
      <label htmlFor="product-sort" className="text-sm font-medium text-slate-700">
        Sort by
      </label>
      <select
        id="product-sort"
        value={sortOptionValue(sortBy, sortOrder)}
        onChange={(event) => {
          const parsed = parseSortOption(event.target.value);
          onChange(parsed.sortBy, parsed.sortOrder);
        }}
        className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
      >
        {productSortOptions.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function ProductListPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const query = parseProductSearchParams(searchParams);
  const { state: productsState, retry: retryProducts } = useProducts(query);
  const { state: categoriesState, retry: retryCategories } = useCategories(100);

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleApplyTextFilters = (values: TextFilterValues): void => {
    updateSearchParams((params) => {
      if (values.search.length > 0) {
        params.set("search", values.search);
      } else {
        params.delete("search");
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

  const handleCategoryChange = (categoryId: number | undefined): void => {
    updateSearchParams((params) => {
      if (categoryId === undefined) {
        params.delete("category_id");
      } else {
        params.set("category_id", String(categoryId));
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

  const hasActiveFilters = hasActiveProductFilters(query);
  const filterKey = `${query.search ?? ""}|${query.minPrice ?? ""}|${query.maxPrice ?? ""}`;
  const totalItems = productsState.status === "success" ? (productsState.pagination?.total_items ?? productsState.products.length) : 0;
  const totalPages = productsState.status === "success" ? (productsState.pagination?.total_pages ?? 0) : 0;

  return (
    <section className="space-y-8">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Catalog</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Products</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Search the catalog, filter by category or price, and open any product for full details.
        </p>
      </header>

      <div className="grid gap-8 lg:grid-cols-[17rem_minmax(0,1fr)]">
        <aside className="lg:sticky lg:top-6 lg:self-start">
          <ProductFilterForm
            key={filterKey}
            initialSearch={query.search ?? ""}
            initialMinPrice={query.minPrice ?? ""}
            initialMaxPrice={query.maxPrice ?? ""}
            categoryId={query.categoryId}
            categoriesState={categoriesState}
            hasActiveFilters={hasActiveFilters}
            onRetryCategories={retryCategories}
            onApplyTextFilters={handleApplyTextFilters}
            onCategoryChange={handleCategoryChange}
            onClearAll={handleClearAll}
          />
        </aside>

        <section aria-labelledby="product-results-heading" className="min-w-0 space-y-5">
          <div className="flex flex-wrap items-center justify-between gap-3">
            <div>
              <h2 id="product-results-heading" className="sr-only">
                Product results
              </h2>
              <p aria-live="polite" className="text-sm font-medium text-slate-600">
                {productsState.status === "success"
                  ? formatProductCount(totalItems)
                  : productsState.status === "loading"
                    ? "Loading products..."
                    : "Products unavailable"}
              </p>
            </div>
            <SortSelect sortBy={query.sortBy} sortOrder={query.sortOrder} onChange={handleSortChange} />
          </div>

          {productsState.status === "loading" && (
            <div role="status" aria-live="polite" className="space-y-4">
              <div className="grid gap-5 sm:grid-cols-2 xl:grid-cols-3">
                {[0, 1, 2, 3, 4, 5].map((item) => (
                  <div key={item} className="h-80 animate-pulse rounded-2xl border border-slate-200 bg-slate-100" />
                ))}
              </div>
            </div>
          )}

          {productsState.status === "error" && (
            <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
              <p>{productsState.message}</p>
              <button
                type="button"
                onClick={retryProducts}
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
                  <p className="mt-2 text-sm text-slate-600">The catalog has fewer pages than the one requested.</p>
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
                      : "Products will appear here once the catalog is ready."}
                  </p>
                </>
              )}
            </div>
          )}

          {productsState.status === "success" && productsState.products.length > 0 && (
            <>
              <ProductGrid
                products={productsState.products}
                className="grid gap-5 sm:grid-cols-2 xl:grid-cols-3"
              />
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
      </div>
    </section>
  );
}
