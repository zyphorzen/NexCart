import { describe, expect, it } from "vitest";

import type { Product } from "../api/types";
import {
  buildProductInput,
  emptyProductFormValues,
  hasProductFormErrors,
  normalizeSlug,
  productFieldErrorsFromDetails,
  productToFormValues,
  validateProductForm,
  type ProductFormValues,
} from "./productValidation";

const validValues: ProductFormValues = {
  category_id: "4",
  name: "Aurora Headphones",
  slug: "Aurora Headphones",
  sku: "aur-001",
  description: "  Clear wireless sound.  ",
  price: "129.99",
  is_active: true,
  images: [
    { url: " https://example.com/front.jpg ", alt_text: " Front view " },
    { url: "https://example.com/side.jpg", alt_text: "" },
  ],
};

describe("admin product validation", () => {
  it("accepts a valid product form", () => {
    const errors = validateProductForm(validValues);
    expect(hasProductFormErrors(errors)).toBe(false);
    expect(errors.imageRows).toEqual({});
  });

  it("reports missing and invalid product fields", () => {
    const errors = validateProductForm({
      ...emptyProductFormValues,
      category_id: "0",
      name: " ",
      slug: "bad!slug",
      sku: "bad sku",
      description: "x".repeat(5001),
      price: "10000000000",
    });
    expect(errors.category_id).toBe("Select a category.");
    expect(errors.name).toBe("Enter a product name of 1 to 150 characters.");
    expect(errors.slug).toBe("Use only letters, numbers, spaces, underscores, or hyphens.");
    expect(errors.sku).toBe("Use only letters, numbers, hyphens, underscores, or periods.");
    expect(errors.description).toBe("Description must be 5000 characters or fewer.");
    expect(errors.price).toBe("Enter a price from 0 to 9999999999.99 with up to two decimals.");
    expect(hasProductFormErrors(errors)).toBe(true);
  });

  it("reports image row and image collection errors", () => {
    const errors = validateProductForm({
      ...validValues,
      images: [
        { url: "https://example.com/has space.jpg", alt_text: "x".repeat(256) },
      ],
    });
    expect(errors.imageRows[0]?.url).toBe("Image URL must not contain whitespace.");
    expect(errors.imageRows[0]?.alt_text).toBe("Alt text must be 255 characters or fewer.");

    const tooMany = validateProductForm({
      ...validValues,
      images: Array.from({ length: 21 }, (_, index) => ({
        url: `https://example.com/${String(index)}.jpg`,
        alt_text: "",
      })),
    });
    expect(tooMany.images).toBe("A product can have at most 20 images.");
  });

  it("normalizes slugs and builds a create input", () => {
    expect(normalizeSlug("  Audio_Devices -- Sale ")).toBe("audio-devices-sale");
    const input = buildProductInput(validValues);
    expect(input).toEqual({
      category_id: 4,
      name: "Aurora Headphones",
      slug: "Aurora Headphones",
      sku: "AUR-001",
      description: "Clear wireless sound.",
      price: "129.99",
      is_active: true,
      images: [
        { url: "https://example.com/front.jpg", alt_text: "Front view" },
        { url: "https://example.com/side.jpg", alt_text: null },
      ],
    });

    const minimal = buildProductInput({
      ...validValues,
      slug: " ",
      description: " ",
      images: [],
    });
    expect(minimal.slug).toBeUndefined();
    expect(minimal.description).toBeNull();
    expect(minimal.images).toEqual([]);
  });

  it("maps product responses into form values and server field errors", () => {
    const product: Product = {
      id: 7,
      category_id: 4,
      name: "Aurora Headphones",
      slug: "aurora-headphones",
      sku: "AUR-001",
      description: null,
      price: "129.99",
      is_active: false,
      images: [
        {
          id: 11,
          url: "https://example.com/front.jpg",
          alt_text: null,
          sort_order: 0,
          created_at: "2026-01-01T00:00:00Z",
          updated_at: "2026-01-01T00:00:00Z",
        },
      ],
      created_at: "2026-01-01T00:00:00Z",
      updated_at: "2026-01-01T00:00:00Z",
    };
    expect(productToFormValues(product)).toEqual({
      category_id: "4",
      name: "Aurora Headphones",
      slug: "aurora-headphones",
      sku: "AUR-001",
      description: "",
      price: "129.99",
      is_active: false,
      images: [{ url: "https://example.com/front.jpg", alt_text: "" }],
    });

    const errors = productFieldErrorsFromDetails([
      { field: "sku", message: "must be unique" },
      { field: "images", message: "must contain at most 20 images" },
      { field: "images[0].url", message: "must not contain whitespace" },
      { field: "images[0].alt_text", message: "must be at most 255 characters" },
      { field: "unknown", message: "ignored" },
    ]);
    expect(errors.sku).toBe("must be unique");
    expect(errors.images).toBe("must contain at most 20 images");
    expect(errors.imageRows[0]).toEqual({
      url: "must not contain whitespace",
      alt_text: "must be at most 255 characters",
    });
    expect(hasProductFormErrors(errors)).toBe(true);
  });
});
