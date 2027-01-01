import { useState, type FormEvent } from "react";
import { Link } from "react-router-dom";

import { ApiError } from "../../api/errors";
import type { Category } from "../../api/types";
import {
  hasProductFormErrors,
  productFieldErrorsFromDetails,
  validateProductForm,
  type ProductField,
  type ProductFormErrors,
  type ProductFormValues,
  type ProductImageFormValues,
} from "../../catalog/productValidation";
import {
  CheckboxField,
  SelectField,
  TextAreaField,
  TextField,
  type SelectOption,
} from "../ui/FormControls";

interface ProductFormProps {
  categories: readonly Category[];
  initialValues: ProductFormValues;
  submitLabel: string;
  submittingLabel: string;
  onSubmit: (values: ProductFormValues) => Promise<void>;
  cancelTo: string;
}

const maximumImages = 20;

function emptyErrors(): ProductFormErrors {
  return { imageRows: {} };
}

export function ProductForm({
  categories,
  initialValues,
  submitLabel,
  submittingLabel,
  onSubmit,
  cancelTo,
}: ProductFormProps) {
  const [values, setValues] = useState<ProductFormValues>(initialValues);
  const [errors, setErrors] = useState<ProductFormErrors>(emptyErrors);
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  const clearFieldError = (field: ProductField): void => {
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

  const clearImageErrors = (): void => {
    setFormError(null);
    setErrors((current) => {
      if (current.images === undefined && Object.keys(current.imageRows).length === 0) {
        return current;
      }
      const next = { ...current };
      delete next.images;
      next.imageRows = {};
      return next;
    });
  };

  const updateTextField = (
    field: Exclude<ProductField, "is_active">,
    value: string,
  ): void => {
    setValues((current) => ({ ...current, [field]: value }));
    clearFieldError(field);
  };

  const updateActive = (checked: boolean): void => {
    setValues((current) => ({ ...current, is_active: checked }));
    clearFieldError("is_active");
  };

  const updateImage = (
    index: number,
    field: keyof ProductImageFormValues,
    value: string,
  ): void => {
    setValues((current) => ({
      ...current,
      images: current.images.map((image, imageIndex) =>
        imageIndex === index ? { ...image, [field]: value } : image,
      ),
    }));
    clearImageErrors();
  };

  const addImage = (): void => {
    setValues((current) => {
      if (current.images.length >= maximumImages) {
        return current;
      }
      return { ...current, images: [...current.images, { url: "", alt_text: "" }] };
    });
    clearImageErrors();
  };

  const removeImage = (index: number): void => {
    setValues((current) => ({
      ...current,
      images: current.images.filter((_, imageIndex) => imageIndex !== index),
    }));
    clearImageErrors();
  };

  const moveImage = (index: number, offset: number): void => {
    setValues((current) => {
      const target = index + offset;
      const moving = current.images[index];
      const replacement = current.images[target];
      if (moving === undefined || replacement === undefined) {
        return current;
      }
      const next = [...current.images];
      next[index] = replacement;
      next[target] = moving;
      return { ...current, images: next };
    });
    clearImageErrors();
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateProductForm(values);
    setErrors(validationErrors);
    if (hasProductFormErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      await onSubmit(values);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = productFieldErrorsFromDetails(caught.details);
        if (hasProductFormErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to save this product. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  const categoryOptions: SelectOption[] = [
    {
      value: "",
      label: categories.length === 0 ? "No categories available" : "Select a category",
    },
    ...categories.map((category) => ({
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
      className="space-y-6"
    >
      {formError !== null && (
        <div
          role="alert"
          className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
        >
          {formError}
        </div>
      )}

      <section
        aria-labelledby="product-details-heading"
        className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
      >
        <h2 id="product-details-heading" className="text-lg font-semibold text-slate-900">
          Product details
        </h2>
        <p className="mt-1 text-sm text-slate-500">
          Set the catalog identity, pricing, and visibility for this product.
        </p>

        <div className="mt-5 grid gap-5 md:grid-cols-2">
          <SelectField
            id="product-category"
            label="Category"
            value={values.category_id}
            onChange={(value) => {
              updateTextField("category_id", value);
            }}
            options={categoryOptions}
            error={errors.category_id}
            hint={
              categories.length === 0
                ? "Create a category before adding products."
                : undefined
            }
            disabled={submitting || categories.length === 0}
          />
          <TextField
            id="product-name"
            label="Name"
            value={values.name}
            onChange={(value) => {
              updateTextField("name", value);
            }}
            error={errors.name}
            maxLength={150}
            autoComplete="off"
            disabled={submitting}
          />
          <TextField
            id="product-slug"
            label="Slug"
            value={values.slug}
            onChange={(value) => {
              updateTextField("slug", value);
            }}
            error={errors.slug}
            maxLength={180}
            autoComplete="off"
            hint="Leave blank to generate from the name when creating, or keep the current slug when editing."
            disabled={submitting}
            optional
          />
          <TextField
            id="product-sku"
            label="SKU"
            value={values.sku}
            onChange={(value) => {
              updateTextField("sku", value);
            }}
            error={errors.sku}
            maxLength={64}
            autoComplete="off"
            disabled={submitting}
          />
          <TextField
            id="product-price"
            label="Price"
            type="text"
            inputMode="decimal"
            value={values.price}
            onChange={(value) => {
              updateTextField("price", value);
            }}
            error={errors.price}
            placeholder="0.00"
            autoComplete="off"
            disabled={submitting}
          />
          <div className="flex items-center md:pt-8">
            <CheckboxField
              id="product-active"
              label="Active"
              checked={values.is_active}
              onChange={updateActive}
              hint="Visible in the customer catalog."
              disabled={submitting}
            />
          </div>
          <div className="md:col-span-2">
            <TextAreaField
              id="product-description"
              label="Description"
              value={values.description}
              onChange={(value) => {
                updateTextField("description", value);
              }}
              error={errors.description}
              maxLength={5000}
              rows={6}
              disabled={submitting}
              optional
            />
          </div>
        </div>
      </section>

      <section
        aria-labelledby="product-images-heading"
        className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
      >
        <div className="flex flex-wrap items-start justify-between gap-3">
          <div>
            <h2 id="product-images-heading" className="text-lg font-semibold text-slate-900">
              Product images
            </h2>
            <p className="mt-1 text-sm text-slate-500">
              Add up to 20 images. The first image is used as the catalog thumbnail.
            </p>
          </div>
          <button
            type="button"
            onClick={addImage}
            disabled={submitting || values.images.length >= maximumImages}
            className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
          >
            Add image
          </button>
        </div>

        {errors.images !== undefined && (
          <p role="alert" className="mt-4 text-sm text-rose-700">
            {errors.images}
          </p>
        )}

        {values.images.length === 0 ? (
          <p className="mt-5 rounded-xl border border-dashed border-slate-300 bg-slate-50 px-4 py-6 text-center text-sm text-slate-500">
            No images added yet.
          </p>
        ) : (
          <ol className="mt-5 space-y-4">
            {values.images.map((image, index) => {
              const rowErrors = errors.imageRows[index];
              const previewUrl = image.url.trim();
              return (
                <li
                  key={index}
                  className="rounded-xl border border-slate-200 bg-slate-50 p-4"
                >
                  <div className="flex flex-wrap items-start gap-4">
                    {previewUrl.length > 0 && (
                      <img
                        src={previewUrl}
                        alt=""
                        className="size-20 shrink-0 rounded-lg border border-slate-200 bg-white object-cover"
                      />
                    )}
                    <div className="min-w-0 flex-1 space-y-4">
                      <div className="grid gap-4 md:grid-cols-2">
                        <TextField
                          id={`product-image-${index}-url`}
                          label={`Image ${index + 1} URL`}
                          type="url"
                          inputMode="url"
                          value={image.url}
                          onChange={(value) => {
                            updateImage(index, "url", value);
                          }}
                          error={rowErrors?.url}
                          maxLength={500}
                          placeholder="https://example.com/image.jpg"
                          autoComplete="off"
                          disabled={submitting}
                        />
                        <TextField
                          id={`product-image-${index}-alt`}
                          label={`Image ${index + 1} alt text`}
                          value={image.alt_text}
                          onChange={(value) => {
                            updateImage(index, "alt_text", value);
                          }}
                          error={rowErrors?.alt_text}
                          maxLength={255}
                          autoComplete="off"
                          disabled={submitting}
                          optional
                        />
                      </div>
                      <div className="flex flex-wrap gap-2">
                        <button
                          type="button"
                          onClick={() => {
                            moveImage(index, -1);
                          }}
                          disabled={submitting || index === 0}
                          aria-label={`Move image ${index + 1} up`}
                          className="rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-100 disabled:cursor-not-allowed disabled:opacity-50"
                        >
                          Move up
                        </button>
                        <button
                          type="button"
                          onClick={() => {
                            moveImage(index, 1);
                          }}
                          disabled={submitting || index === values.images.length - 1}
                          aria-label={`Move image ${index + 1} down`}
                          className="rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-100 disabled:cursor-not-allowed disabled:opacity-50"
                        >
                          Move down
                        </button>
                        <button
                          type="button"
                          onClick={() => {
                            removeImage(index);
                          }}
                          disabled={submitting}
                          aria-label={`Remove image ${index + 1}`}
                          className="rounded-lg border border-rose-300 bg-white px-3 py-1.5 text-xs font-medium text-rose-700 transition-colors hover:border-rose-400 hover:bg-rose-50 disabled:cursor-not-allowed disabled:opacity-60"
                        >
                          Remove
                        </button>
                      </div>
                    </div>
                  </div>
                </li>
              );
            })}
          </ol>
        )}
      </section>

      <div className="flex flex-wrap items-center gap-3">
        <button
          type="submit"
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
        >
          {submitting ? submittingLabel : submitLabel}
        </button>
        <Link
          to={cancelTo}
          className="inline-flex items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
        >
          Cancel
        </Link>
      </div>
    </form>
  );
}
