import type { Product } from "../../api/types";
import { ProductCard } from "./ProductCard";

interface ProductGridProps {
  products: readonly Product[];
  className?: string;
}

export function ProductGrid({ products, className = "grid gap-5 sm:grid-cols-2 lg:grid-cols-3" }: ProductGridProps) {
  return (
    <div className={className}>
      {products.map((product) => (
        <ProductCard key={product.id} product={product} />
      ))}
    </div>
  );
}
