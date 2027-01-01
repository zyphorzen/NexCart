import { useState } from "react";

import type { Product, ProductImage } from "../../api/types";

interface ProductImageGalleryProps {
  product: Product;
}

function imageAltText(product: Product, image: ProductImage, index: number): string {
  if (image.alt_text !== null && image.alt_text.trim().length > 0) {
    return image.alt_text;
  }
  return `${product.name} image ${index + 1}`;
}

export function ProductImageGallery({ product }: ProductImageGalleryProps) {
  const [selectedIndex, setSelectedIndex] = useState(0);
  const images = product.images;
  const activeImage = images[selectedIndex];

  if (activeImage === undefined) {
    return (
      <div
        role="img"
        aria-label={`${product.name} has no image available`}
        className="flex aspect-square items-center justify-center rounded-2xl border border-slate-200 bg-slate-100 px-6 text-center text-sm font-medium text-slate-500"
      >
        No image available
      </div>
    );
  }

  return (
    <div className="space-y-3">
      <div className="overflow-hidden rounded-2xl border border-slate-200 bg-slate-100">
        <img
          src={activeImage.url}
          alt={imageAltText(product, activeImage, selectedIndex)}
          className="aspect-square h-full w-full object-cover"
        />
      </div>

      {images.length > 1 && (
        <ul className="grid grid-cols-4 gap-3 sm:grid-cols-5" aria-label="Product images">
          {images.map((image, index) => {
            const alt = imageAltText(product, image, index);
            const isSelected = index === selectedIndex;
            return (
              <li key={image.id}>
                <button
                  type="button"
                  onClick={() => {
                    setSelectedIndex(index);
                  }}
                  aria-label={`Show image ${index + 1}: ${alt}`}
                  aria-pressed={isSelected}
                  className={`block w-full overflow-hidden rounded-xl border-2 bg-slate-100 transition-colors ${
                    isSelected ? "border-brand-600" : "border-transparent hover:border-slate-300"
                  }`}
                >
                  <img src={image.url} alt="" loading="lazy" className="aspect-square h-full w-full object-cover" />
                </button>
              </li>
            );
          })}
        </ul>
      )}
    </div>
  );
}
