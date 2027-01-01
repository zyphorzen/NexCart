import type {
  ApiErrorDetail,
  Category,
  CreateCategoryInput,
} from "../api/types";
import { parsePositiveInteger } from "./productQuery";
import { normalizeSlug } from "./productValidation";

export interface CategoryFormValues {
  name: string;
  slug: string;
  description: string;
  parent_id: string;
  is_active: boolean;
}

export type CategoryField = "name" | "slug" | "description" | "parent_id" | "is_active";

export type CategoryFormErrors = Partial<Record<CategoryField, string>>;

export const emptyCategoryFormValues: CategoryFormValues = {
  name: "",
  slug: "",
  description: "",
  parent_id: "",
  is_active: true,
};

const slugPattern = /^[A-Za-z0-9 _-]+$/u;
const categoryFields: readonly CategoryField[] = [
  "name",
  "slug",
  "description",
  "parent_id",
  "is_active",
];

export function validateCategoryForm(values: CategoryFormValues): CategoryFormErrors {
  const errors: CategoryFormErrors = {};

  const name = values.name.trim();
  if (name.length === 0 || name.length > 100) {
    errors.name = "Enter a category name of 1 to 100 characters.";
  }

  const slug = values.slug.trim();
  if (slug.length > 0) {
    if (!slugPattern.test(slug)) {
      errors.slug = "Use only letters, numbers, spaces, underscores, or hyphens.";
    } else {
      const normalized = normalizeSlug(slug);
      if (normalized.length === 0 || normalized.length > 120) {
        errors.slug = "Enter a slug of 1 to 120 characters.";
      }
    }
  }

  if (values.description.trim().length > 500) {
    errors.description = "Description must be 500 characters or fewer.";
  }

  if (values.parent_id.trim().length > 0 && parsePositiveInteger(values.parent_id) === undefined) {
    errors.parent_id = "Select a valid parent category.";
  }

  return errors;
}

export function hasCategoryFormErrors(errors: CategoryFormErrors): boolean {
  return Object.keys(errors).length > 0;
}

export function buildCategoryInput(values: CategoryFormValues): CreateCategoryInput {
  const description = values.description.trim();
  const input: CreateCategoryInput = {
    name: values.name.trim(),
    description: description.length > 0 ? description : null,
    parent_id: parsePositiveInteger(values.parent_id) ?? null,
    is_active: values.is_active,
  };
  const slug = values.slug.trim();
  if (slug.length > 0) {
    input.slug = slug;
  }
  return input;
}

export function categoryToFormValues(category: Category): CategoryFormValues {
  return {
    name: category.name,
    slug: category.slug,
    description: category.description ?? "",
    parent_id: category.parent_id === null ? "" : String(category.parent_id),
    is_active: category.is_active,
  };
}

export function categoryFieldErrorsFromDetails(details: readonly ApiErrorDetail[]): CategoryFormErrors {
  const errors: CategoryFormErrors = {};
  for (const detail of details) {
    const field = categoryFields.find((candidate) => candidate === detail.field);
    if (field !== undefined) {
      errors[field] = detail.message;
    }
  }
  return errors;
}
