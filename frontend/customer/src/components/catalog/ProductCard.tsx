import { Link } from "react-router-dom";

import type { Product } from "../../api/types";
import { formatPrice } from "../../catalog/format";

interface ProductCardProps {
  product: Product;
}

export function ProductCard({ product }: ProductCardProps) {
  const image = product.images[0];

  return (
    <article className="group flex h-full flex-col overflow-hidden rounded-2xl border border-slate-200 bg-white shadow-sm transition-shadow hover:shadow-md">
      <Link to={`/products/${product.id}`} className="flex h-full flex-col focus:outline-none">
        <div className="relative aspect-[4/3] overflow-hidden bg-slate-100">
          {image === undefined ? (
            <div className="flex h-full items-center justify-center px-4 text-center text-sm font-medium text-slate-500">
              No image available
            </div>
          ) : (
            <img
              src={image.url}
              alt={image.alt_text ?? product.name}
              loading="lazy"
              className="h-full w-full object-cover transition-transform duration-300 group-hover:scale-105"
            />
          )}
        </div>
        <div className="flex flex-1 flex-col gap-2 p-4">
          <h2 className="line-clamp-2 text-base font-semibold text-slate-900 group-hover:text-brand-700">
            {product.name}
          </h2>
          <p className="line-clamp-2 text-sm leading-5 text-slate-600">
            {product.description ?? "View product details and pricing."}
          </p>
          <div className="mt-auto flex items-center justify-between gap-3 pt-2">
            <span className="text-base font-semibold text-slate-900">{formatPrice(product.price)}</span>
            <span className="text-sm font-medium text-brand-700">View details</span>
          </div>
        </div>
      </Link>
    </article>
  );
}
