import { describe, expect, it } from "vitest";

import type { Category } from "../api/types";
import {
  buildCategoryInput,
  categoryFieldErrorsFromDetails,
  categoryToFormValues,
  emptyCategoryFormValues,
  hasCategoryFormErrors,
  validateCategoryForm,
  type CategoryFormValues,
} from "./categoryValidation";

const validValues: CategoryFormValues = {
  name: "  Audio  ",
  slug: "Audio_Devices",
  description: "  Headphones and speakers.  ",
  parent_id: "2",
  is_active: false,
};

describe("admin category validation", () => {
  it("accepts a valid category form", () => {
    const errors = validateCategoryForm(validValues);
    expect(hasCategoryFormErrors(errors)).toBe(false);
  });

  it("reports invalid category fields", () => {
    const errors = validateCategoryForm({
      ...emptyCategoryFormValues,
      name: " ",
      slug: "bad!slug",
      description: "x".repeat(501),
      parent_id: "abc",
    });
    expect(errors.name).toBe("Enter a category name of 1 to 100 characters.");
    expect(errors.slug).toBe("Use only letters, numbers, spaces, underscores, or hyphens.");
    expect(errors.description).toBe("Description must be 500 characters or fewer.");
    expect(errors.parent_id).toBe("Select a valid parent category.");
    expect(hasCategoryFormErrors(errors)).toBe(true);
  });

  it("builds category input and response form values", () => {
    expect(buildCategoryInput(validValues)).toEqual({
      name: "Audio",
      slug: "Audio_Devices",
      description: "Headphones and speakers.",
      parent_id: 2,
      is_active: false,
    });

    expect(
      buildCategoryInput({
        ...emptyCategoryFormValues,
        name: "Home",
        slug: " ",
        description: " ",
      }),
    ).toEqual({
      name: "Home",
      description: null,
      parent_id: null,
      is_active: true,
    });

    const category: Category = {
      id: 2,
      parent_id: 1,
      name: "Audio",
      slug: "audio",
      description: null,
      is_active: true,
      created_at: "2026-01-01T00:00:00Z",
      updated_at: "2026-01-01T00:00:00Z",
    };
    expect(categoryToFormValues(category)).toEqual({
      name: "Audio",
      slug: "audio",
      description: "",
      parent_id: "1",
      is_active: true,
    });
  });

  it("maps server field errors", () => {
    const errors = categoryFieldErrorsFromDetails([
      { field: "slug", message: "A category with this slug already exists." },
      { field: "parent_id", message: "must not create a parent cycle" },
      { field: "unknown", message: "ignored" },
    ]);
    expect(errors).toEqual({
      slug: "A category with this slug already exists.",
      parent_id: "must not create a parent cycle",
    });
  });
});
