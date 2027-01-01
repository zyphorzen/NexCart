import { useState, type FormEvent } from "react";

import { ApiError } from "../../api/errors";
import type { Category } from "../../api/types";
import {
  categoryFieldErrorsFromDetails,
  hasCategoryFormErrors,
  validateCategoryForm,
  type CategoryField,
  type CategoryFormErrors,
  type CategoryFormValues,
} from "../../catalog/categoryValidation";
import {
  CheckboxField,
  SelectField,
  TextAreaField,
  TextField,
  type SelectOption,
} from "../ui/FormControls";

interface CategoryFormProps {
  categories: readonly Category[];
  initialValues: CategoryFormValues;
  excludeCategoryId?: number | undefined;
  submitLabel: string;
  submittingLabel: string;
  onSubmit: (values: CategoryFormValues) => Promise<void>;
  onCancel: () => void;
}

export function CategoryForm({
  categories,
  initialValues,
  excludeCategoryId,
  submitLabel,
  submittingLabel,
  onSubmit,
  onCancel,
}: CategoryFormProps) {
  const [values, setValues] = useState<CategoryFormValues>(initialValues);
  const [errors, setErrors] = useState<CategoryFormErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  const clearFieldError = (field: CategoryField): void => {
    setFormError(null);
    setErrors((current) => {
      if (current[field] === undefined) {
        return current;
      }
      const next = { ...current };
      delete next[field];
      return next;
    });
  };

  const updateTextField = (field: Exclude<CategoryField, "is_active">, value: string): void => {
    setValues((current) => ({ ...current, [field]: value }));
    clearFieldError(field);
  };

  const updateActive = (checked: boolean): void => {
    setValues((current) => ({ ...current, is_active: checked }));
    clearFieldError("is_active");
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateCategoryForm(values);
    setErrors(validationErrors);
    if (hasCategoryFormErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      await onSubmit(values);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = categoryFieldErrorsFromDetails(caught.details);
        if (hasCategoryFormErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to save this category. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  const parentOptions: SelectOption[] = [
    { value: "", label: "No parent category" },
    ...categories
      .filter((category) => category.id !== excludeCategoryId)
      .map((category) => ({
        value: String(category.id),
        label: category.is_active ? category.name : `${category.name} (inactive)`,
      })),
  ];

  return (
    <form
      noValidate
      onSubmit={(event) => {
        void handleSubmit(event);
      }}
      className="space-y-5 rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
    >
      <div>
        <h2 className="text-lg font-semibold text-slate-900">
          {excludeCategoryId === undefined ? "New category" : "Edit category"}
        </h2>
        <p className="mt-1 text-sm text-slate-500">
          Organize products into browsable catalog groups.
        </p>
      </div>

      {formError !== null && (
        <div
          role="alert"
          className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
        >
          {formError}
        </div>
      )}

      <div className="grid gap-5 md:grid-cols-2">
        <TextField
          id="category-name"
          label="Name"
          value={values.name}
          onChange={(value) => {
            updateTextField("name", value);
          }}
          error={errors.name}
          maxLength={100}
          autoComplete="off"
          disabled={submitting}
        />
        <TextField
          id="category-slug"
          label="Slug"
          value={values.slug}
          onChange={(value) => {
            updateTextField("slug", value);
          }}
          error={errors.slug}
          maxLength={120}
          autoComplete="off"
          hint="Leave blank to generate from the name when creating, or keep the current slug when editing."
          disabled={submitting}
          optional
        />
        <SelectField
          id="category-parent"
          label="Parent category"
          value={values.parent_id}
          onChange={(value) => {
            updateTextField("parent_id", value);
          }}
          options={parentOptions}
          error={errors.parent_id}
          disabled={submitting}
        />
        <div className="flex items-center md:pt-8">
          <CheckboxField
            id="category-active"
            label="Active"
            checked={values.is_active}
            onChange={updateActive}
            hint="Visible in the customer catalog."
            disabled={submitting}
          />
        </div>
        <div className="md:col-span-2">
          <TextAreaField
            id="category-description"
            label="Description"
            value={values.description}
            onChange={(value) => {
              updateTextField("description", value);
            }}
            error={errors.description}
            maxLength={500}
            rows={4}
            disabled={submitting}
            optional
          />
        </div>
      </div>

      <div className="flex flex-wrap items-center gap-3">
        <button
          type="submit"
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
        >
          {submitting ? submittingLabel : submitLabel}
        </button>
        <button
          type="button"
          onClick={onCancel}
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
        >
          Cancel
        </button>
      </div>
    </form>
  );
}
