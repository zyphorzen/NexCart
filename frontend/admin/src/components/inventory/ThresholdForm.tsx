import { useState, type FormEvent } from "react";

import { ApiError } from "../../api/errors";
import {
  hasThresholdFormErrors,
  thresholdFieldErrorsFromDetails,
  validateThresholdForm,
  type ThresholdField,
  type ThresholdFormErrors,
  type ThresholdFormValues,
} from "../../inventory/inventoryValidation";
import { TextField } from "../ui/FormControls";

interface ThresholdFormProps {
  initialThreshold: number;
  onSubmit: (values: ThresholdFormValues) => Promise<void>;
}

export function ThresholdForm({ initialThreshold, onSubmit }: ThresholdFormProps) {
  const [values, setValues] = useState<ThresholdFormValues>({
    low_stock_threshold: String(initialThreshold),
  });
  const [errors, setErrors] = useState<ThresholdFormErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  const clearFieldError = (field: ThresholdField): void => {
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

  const updateThreshold = (value: string): void => {
    setValues({ low_stock_threshold: value });
    clearFieldError("low_stock_threshold");
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateThresholdForm(values);
    setErrors(validationErrors);
    if (hasThresholdFormErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      await onSubmit(values);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = thresholdFieldErrorsFromDetails(caught.details);
        if (hasThresholdFormErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to update the low-stock threshold. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <section
      aria-labelledby="inventory-threshold-heading"
      className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
    >
      <h2 id="inventory-threshold-heading" className="text-lg font-semibold text-slate-900">
        Low-stock threshold
      </h2>
      <p className="mt-1 text-sm text-slate-500">
        Available stock at or below this value is marked as low stock.
      </p>

      <form
        noValidate
        aria-label="Update low-stock threshold"
        onSubmit={(event) => {
          void handleSubmit(event);
        }}
        className="mt-5 space-y-4"
      >
        {formError !== null && (
          <div
            role="alert"
            className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
          >
            {formError}
          </div>
        )}

        <TextField
          id="inventory-low-stock-threshold"
          label="Low-stock threshold"
          value={values.low_stock_threshold}
          onChange={updateThreshold}
          error={errors.low_stock_threshold}
          inputMode="numeric"
          maxLength={10}
          hint="Enter a whole number from 0 to 1000000000."
          autoComplete="off"
          disabled={submitting}
        />

        <button
          type="submit"
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
        >
          {submitting ? "Saving..." : "Save threshold"}
        </button>
      </form>
    </section>
  );
}
