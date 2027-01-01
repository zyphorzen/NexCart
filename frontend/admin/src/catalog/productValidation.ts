import type {
  ApiErrorDetail,
  CreateProductInput,
  Product,
  ProductImageInput,
} from "../api/types";
import {
  isValidPriceAmount,
  parsePositiveInteger,
} from "./productQuery";

export interface ProductImageFormValues {
  url: string;
  alt_text: string;
}

export interface ProductFormValues {
  category_id: string;
  name: string;
  slug: string;
  sku: string;
  description: string;
  price: string;
  is_active: boolean;
  images: ProductImageFormValues[];
}

export type ProductField =
  | "category_id"
  | "name"
  | "slug"
  | "sku"
  | "description"
  | "price"
  | "is_active";

export interface ProductImageRowErrors {
  url?: string;
  alt_text?: string;
}

export type ProductFormErrors = Partial<Record<ProductField, string>> & {
  images?: string;
  imageRows: Record<number, ProductImageRowErrors>;
};

export const emptyProductFormValues: ProductFormValues = {
  category_id: "",
  name: "",
  slug: "",
  sku: "",
  description: "",
  price: "",
  is_active: true,
  images: [],
};

const slugPattern = /^[A-Za-z0-9 _-]+$/u;
const skuPattern = /^[A-Za-z0-9._-]+$/u;
const whitespacePattern = /\s/u;
const productFields: readonly ProductField[] = [
  "category_id",
  "name",
  "slug",
  "sku",
  "description",
  "price",
  "is_active",
];
const imageDetailPattern = /^images\[([0-9]+)\]\.(url|alt_text)$/u;

export function normalizeSlug(value: string): string {
  return value
    .trim()
    .toLowerCase()
    .replace(/[ _-]+/gu, "-")
    .replace(/^-+|-+$/gu, "");
}

function validateSlug(value: string, maximumLength: number): string | undefined {
  const trimmed = value.trim();
  if (trimmed.length === 0) {
    return undefined;
  }
  if (!slugPattern.test(trimmed)) {
    return "Use only letters, numbers, spaces, underscores, or hyphens.";
  }
  const normalized = normalizeSlug(trimmed);
  if (normalized.length === 0 || normalized.length > maximumLength) {
    return `Enter a slug of 1 to ${maximumLength} characters.`;
  }
  return undefined;
}

export function validateProductForm(values: ProductFormValues): ProductFormErrors {
  const errors: ProductFormErrors = { imageRows: {} };

  if (parsePositiveInteger(values.category_id) === undefined) {
    errors.category_id = "Select a category.";
  }

  const name = values.name.trim();
  if (name.length === 0 || name.length > 150) {
    errors.name = "Enter a product name of 1 to 150 characters.";
  }

  const slugError = validateSlug(values.slug, 180);
  if (slugError !== undefined) {
    errors.slug = slugError;
  }

  const sku = values.sku.trim();
  if (sku.length === 0 || sku.length > 64) {
    errors.sku = "Enter an SKU of 1 to 64 characters.";
  } else if (!skuPattern.test(sku)) {
    errors.sku = "Use only letters, numbers, hyphens, underscores, or periods.";
  }

  if (values.description.trim().length > 5000) {
    errors.description = "Description must be 5000 characters or fewer.";
  }

  if (!isValidPriceAmount(values.price)) {
    errors.price = "Enter a price from 0 to 9999999999.99 with up to two decimals.";
  }

  if (values.images.length > 20) {
    errors.images = "A product can have at most 20 images.";
  }

  values.images.forEach((image, index) => {
    const rowErrors: ProductImageRowErrors = {};
    const url = image.url.trim();
    if (url.length === 0 || url.length > 500) {
      rowErrors.url = "Enter an image URL of 1 to 500 characters.";
    } else if (whitespacePattern.test(url)) {
      rowErrors.url = "Image URL must not contain whitespace.";
    }
    if (image.alt_text.trim().length > 255) {
      rowErrors.alt_text = "Alt text must be 255 characters or fewer.";
    }
    if (Object.keys(rowErrors).length > 0) {
      errors.imageRows[index] = rowErrors;
    }
  });

  return errors;
}

export function hasProductFormErrors(errors: ProductFormErrors): boolean {
  return (
    Object.keys(errors).some((key) => key !== "imageRows") ||
    Object.keys(errors.imageRows).length > 0
  );
}

function buildImageInputs(images: readonly ProductImageFormValues[]): ProductImageInput[] {
  return images.map((image) => {
    const altText = image.alt_text.trim();
    return {
      url: image.url.trim(),
      alt_text: altText.length > 0 ? altText : null,
    };
  });
}

export function buildProductInput(values: ProductFormValues): CreateProductInput {
  const categoryId = parsePositiveInteger(values.category_id);
  if (categoryId === undefined) {
    throw new Error("A category must be selected.");
  }
  const description = values.description.trim();
  const input: CreateProductInput = {
    category_id: categoryId,
    name: values.name.trim(),
    sku: values.sku.trim().toUpperCase(),
    description: description.length > 0 ? description : null,
    price: values.price.trim(),
    is_active: values.is_active,
    images: buildImageInputs(values.images),
  };
  const slug = values.slug.trim();
  if (slug.length > 0) {
    input.slug = slug;
  }
  return input;
}

export function productToFormValues(product: Product): ProductFormValues {
  return {
    category_id: String(product.category_id),
    name: product.name,
    slug: product.slug,
    sku: product.sku,
    description: product.description ?? "",
    price: product.price,
    is_active: product.is_active,
    images: product.images.map((image) => ({
      url: image.url,
      alt_text: image.alt_text ?? "",
    })),
  };
}

export function productFieldErrorsFromDetails(details: readonly ApiErrorDetail[]): ProductFormErrors {
  const errors: ProductFormErrors = { imageRows: {} };
  for (const detail of details) {
    const field = productFields.find((candidate) => candidate === detail.field);
    if (field !== undefined) {
      errors[field] = detail.message;
      continue;
    }
    if (detail.field === "images") {
      errors.images = detail.message;
      continue;
    }
    const match = imageDetailPattern.exec(detail.field);
    if (match === null) {
      continue;
    }
    const index = Number(match[1]);
    const rowField = match[2];
    if (!Number.isSafeInteger(index) || (rowField !== "url" && rowField !== "alt_text")) {
      continue;
    }
    const row = errors.imageRows[index] ?? {};
    row[rowField] = detail.message;
    errors.imageRows[index] = row;
  }
  return errors;
}
