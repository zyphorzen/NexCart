import { Link, useParams } from "react-router-dom";

import { formatPrice } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { AddToCartPanel } from "../components/cart/AddToCartPanel";
import { ProductImageGallery } from "../components/catalog/ProductImageGallery";
import { useProduct } from "../hooks/useProduct";

export function ProductDetailPage() {
  const params = useParams();
  const rawId = params.id;
  const productId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state, retry } = useProduct(productId);

  if (state.status === "loading") {
    return (
      <section
        role="status"
        aria-live="polite"
        className="mx-auto max-w-4xl space-y-4 rounded-2xl border border-slate-200 bg-white p-8 shadow-sm"
      >
        <p className="text-sm font-medium text-slate-600">Loading product details...</p>
        <div className="grid gap-6 lg:grid-cols-2">
          <div className="aspect-square animate-pulse rounded-2xl bg-slate-100" />
          <div className="space-y-3">
            <div className="h-8 w-3/4 animate-pulse rounded-lg bg-slate-100" />
            <div className="h-6 w-1/3 animate-pulse rounded-lg bg-slate-100" />
            <div className="h-24 animate-pulse rounded-lg bg-slate-100" />
          </div>
        </div>
      </section>
    );
  }

  if (state.status === "not_found") {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
        <p className="text-sm font-semibold tracking-[0.2em] text-brand-700 uppercase">Catalog</p>
        <h1 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">Product not found</h1>
        <p className="mt-3 text-sm leading-6 text-slate-600">
          This product does not exist or is no longer available in the catalog.
        </p>
        <Link
          to="/products"
          className="mt-6 inline-flex items-center rounded-lg bg-brand-600 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
        >
          Back to products
        </Link>
      </section>
    );
  }

  if (state.status === "error") {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-rose-200 bg-rose-50 p-6 text-sm text-rose-800 shadow-sm">
        <h1 className="text-lg font-semibold">Unable to load this product</h1>
        <p role="alert" className="mt-2">
          {state.message}
        </p>
        <div className="mt-4 flex flex-wrap gap-3">
          <button
            type="button"
            onClick={retry}
            className="inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try again
          </button>
          <Link
            to="/products"
            className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
          >
            Back to products
          </Link>
        </div>
      </section>
    );
  }

  const { product } = state;

  return (
    <article className="space-y-8">
      <nav aria-label="Breadcrumb">
        <ol className="flex flex-wrap items-center gap-2 text-sm text-slate-500">
          <li>
            <Link to="/" className="hover:text-brand-700">
              Home
            </Link>
          </li>
          <li aria-hidden="true">/</li>
          <li>
            <Link to="/products" className="hover:text-brand-700">
              Products
            </Link>
          </li>
          <li aria-hidden="true">/</li>
          <li aria-current="page" className="max-w-64 truncate font-medium text-slate-700">
            {product.name}
          </li>
        </ol>
      </nav>

      <div className="grid gap-8 lg:grid-cols-2 lg:items-start">
        <ProductImageGallery key={product.id} product={product} />

        <div className="space-y-6">
          <div>
            <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Product details</p>
            <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900 sm:text-4xl">{product.name}</h1>
            <p className="mt-4 text-3xl font-bold text-slate-900">{formatPrice(product.price)}</p>
          </div>

          <section className="rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
            <h2 className="text-sm font-semibold tracking-wide text-slate-900 uppercase">Description</h2>
            <p className="mt-3 text-sm leading-7 whitespace-pre-line text-slate-700">
              {product.description ?? "No description is available for this product."}
            </p>
          </section>

          <dl className="grid gap-3 sm:grid-cols-2">
            <div className="rounded-xl border border-slate-200 bg-white px-4 py-3 shadow-sm">
              <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">SKU</dt>
              <dd className="mt-1 text-sm font-medium break-all text-slate-900">{product.sku}</dd>
            </div>
            <div className="rounded-xl border border-slate-200 bg-white px-4 py-3 shadow-sm">
              <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Availability</dt>
              <dd className="mt-1 text-sm font-medium text-slate-900">Available in catalog</dd>
            </div>
          </dl>

          <AddToCartPanel productId={product.id} productName={product.name} />

          <div className="flex flex-wrap gap-3">
            <Link
              to="/products"
              className="inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
            >
              Continue shopping
            </Link>
            <Link
              to={`/products?category_id=${product.category_id}`}
              className="inline-flex items-center rounded-lg border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
            >
              More from this category
            </Link>
          </div>
        </div>
      </div>
    </article>
  );
}
