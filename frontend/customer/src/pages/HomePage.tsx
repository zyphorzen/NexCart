import { useState, type FormEvent } from "react";
import { Link, useNavigate } from "react-router-dom";

import { HealthStatusCard } from "../components/HealthStatusCard";
import { ProductGrid } from "../components/catalog/ProductGrid";
import { useCategories } from "../hooks/useCategories";
import { useHealthCheck } from "../hooks/useHealthCheck";
import { useProducts } from "../hooks/useProducts";

const featuredQuery = {
  page: 1,
  perPage: 6,
  search: undefined,
  categoryId: undefined,
  minPrice: undefined,
  maxPrice: undefined,
  sortBy: "created_at",
  sortOrder: "desc",
} as const;

export function HomePage() {
  const navigate = useNavigate();
  const { state: healthState, retry: retryHealth } = useHealthCheck();
  const { state: categoriesState, retry: retryCategories } = useCategories(100);
  const { state: productsState, retry: retryProducts } = useProducts(featuredQuery);
  const [searchTerm, setSearchTerm] = useState("");

  const handleSearch = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    const query = searchTerm.trim();
    void navigate(query.length > 0 ? `/products?search=${encodeURIComponent(query)}` : "/products");
  };

  return (
    <div className="space-y-14">
      <section className="overflow-hidden rounded-3xl border border-brand-100 bg-linear-to-br from-white via-brand-50 to-brand-100 p-6 shadow-sm sm:p-10 lg:p-12">
        <div className="max-w-3xl">
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Welcome to NexCart</p>
          <h1 className="mt-3 text-3xl font-bold tracking-tight text-slate-900 sm:text-4xl lg:text-5xl">
            One storefront for every product you love.
          </h1>
          <p className="mt-4 max-w-2xl text-base leading-7 text-slate-600 sm:text-lg">
            Browse the catalog, compare prices, and find the right products from one responsive shopping experience.
          </p>

          <form onSubmit={handleSearch} className="mt-8 flex max-w-xl flex-col gap-3 sm:flex-row">
            <label htmlFor="home-search" className="sr-only">
              Search the catalog
            </label>
            <input
              id="home-search"
              type="search"
              value={searchTerm}
              onChange={(event) => {
                setSearchTerm(event.target.value);
              }}
              maxLength={100}
              placeholder="Search products by name, SKU, or description"
              className="min-w-0 flex-1 rounded-xl border border-slate-300 bg-white px-4 py-3 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
            />
            <button
              type="submit"
              className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-5 py-3 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
            >
              Search
            </button>
          </form>

          <div className="mt-5 flex flex-wrap gap-3">
            <Link
              to="/products"
              className="inline-flex items-center rounded-lg border border-brand-200 bg-white px-4 py-2 text-sm font-medium text-brand-700 transition-colors hover:border-brand-300 hover:bg-brand-50"
            >
              Browse all products
            </Link>
          </div>
        </div>
      </section>

      <section aria-labelledby="categories-heading">
        <div className="flex flex-wrap items-end justify-between gap-3">
          <div>
            <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Categories</p>
            <h2 id="categories-heading" className="mt-1 text-2xl font-bold tracking-tight text-slate-900">
              Shop by category
            </h2>
          </div>
          <Link to="/products" className="text-sm font-semibold text-brand-700 hover:text-brand-800">
            View all products
          </Link>
        </div>

        <div className="mt-5">
          {categoriesState.status === "loading" && (
            <div role="status" aria-live="polite" className="space-y-4">
              <p className="text-sm text-slate-500">Loading categories...</p>
              <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-3">
                {[0, 1, 2].map((item) => (
                  <div key={item} className="h-24 animate-pulse rounded-2xl border border-slate-200 bg-slate-100" />
                ))}
              </div>
            </div>
          )}

          {categoriesState.status === "error" && (
            <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
              <p>{categoriesState.message}</p>
              <button
                type="button"
                onClick={retryCategories}
                className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
              >
                Try again
              </button>
            </div>
          )}

          {categoriesState.status === "success" && categoriesState.categories.length === 0 && (
            <p className="rounded-2xl border border-slate-200 bg-white p-5 text-sm text-slate-600">
              Categories will appear here once they are available.
            </p>
          )}

          {categoriesState.status === "success" && categoriesState.categories.length > 0 && (
            <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-3">
              {categoriesState.categories.slice(0, 6).map((category) => (
                <Link
                  key={category.id}
                  to={`/products?category_id=${category.id}`}
                  className="group rounded-2xl border border-slate-200 bg-white p-5 shadow-sm transition-colors hover:border-brand-300 hover:bg-brand-50/40"
                >
                  <h3 className="text-base font-semibold text-slate-900 group-hover:text-brand-700">
                    {category.name}
                  </h3>
                  <p className="mt-2 line-clamp-2 text-sm leading-6 text-slate-600">
                    {category.description ?? "Browse products in this category."}
                  </p>
                </Link>
              ))}
            </div>
          )}
        </div>
      </section>

      <section aria-labelledby="featured-products-heading">
        <div className="flex flex-wrap items-end justify-between gap-3">
          <div>
            <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Catalog</p>
            <h2 id="featured-products-heading" className="mt-1 text-2xl font-bold tracking-tight text-slate-900">
              Featured products
            </h2>
          </div>
          <Link to="/products" className="text-sm font-semibold text-brand-700 hover:text-brand-800">
            See the full catalog
          </Link>
        </div>

        <div className="mt-5">
          {productsState.status === "loading" && (
            <div role="status" aria-live="polite" className="space-y-4">
              <p className="text-sm text-slate-500">Loading featured products...</p>
              <div className="grid gap-5 sm:grid-cols-2 lg:grid-cols-3">
                {[0, 1, 2].map((item) => (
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
            <p className="rounded-2xl border border-slate-200 bg-white p-5 text-sm text-slate-600">
              Products will appear here once the catalog is ready.
            </p>
          )}

          {productsState.status === "success" && productsState.products.length > 0 && (
            <ProductGrid products={productsState.products} />
          )}
        </div>
      </section>

      <HealthStatusCard state={healthState} onRetry={retryHealth} />
    </div>
  );
}
