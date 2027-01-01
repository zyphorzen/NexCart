import { useState, type FormEvent } from "react";

import { ApiError } from "../../api/errors";
import {
  adjustmentFieldErrorsFromDetails,
  emptyAdjustmentFormValues,
  hasAdjustmentFormErrors,
  validateAdjustmentForm,
  type AdjustmentField,
  type AdjustmentFormErrors,
  type AdjustmentFormValues,
} from "../../inventory/inventoryValidation";
import { TextAreaField, TextField } from "../ui/FormControls";

interface AdjustmentFormProps {
  onSubmit: (values: AdjustmentFormValues) => Promise<void>;
}

export function AdjustmentForm({ onSubmit }: AdjustmentFormProps) {
  const [values, setValues] = useState<AdjustmentFormValues>(emptyAdjustmentFormValues);
  const [errors, setErrors] = useState<AdjustmentFormErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  const clearFieldError = (field: AdjustmentField): void => {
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

  const updateDelta = (value: string): void => {
    setValues((current) => ({ ...current, delta: value }));
    clearFieldError("delta");
  };

  const updateReason = (value: string): void => {
    setValues((current) => ({ ...current, reason: value }));
    clearFieldError("reason");
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateAdjustmentForm(values);
    setErrors(validationErrors);
    if (hasAdjustmentFormErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      await onSubmit(values);
      setValues(emptyAdjustmentFormValues);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = adjustmentFieldErrorsFromDetails(caught.details);
        if (hasAdjustmentFormErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to apply this stock adjustment. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <section
      aria-labelledby="inventory-adjustment-heading"
      className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
    >
      <h2 id="inventory-adjustment-heading" className="text-lg font-semibold text-slate-900">
        Stock adjustment
      </h2>
      <p className="mt-1 text-sm text-slate-500">
        Record a signed stock change. On-hand stock cannot fall below reserved stock.
      </p>

      <form
        noValidate
        aria-label="Apply stock adjustment"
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
          id="inventory-adjustment-delta"
          label="Quantity change"
          value={values.delta}
          onChange={updateDelta}
          error={errors.delta}
          inputMode="numeric"
          maxLength={11}
          placeholder="e.g. 25 or -5"
          hint="Positive values add stock; negative values remove stock."
          autoComplete="off"
          disabled={submitting}
        />

        <TextAreaField
          id="inventory-adjustment-reason"
          label="Reason"
          value={values.reason}
          onChange={updateReason}
          error={errors.reason}
          rows={3}
          maxLength={255}
          placeholder="Restock, damaged units, stock count correction"
          disabled={submitting}
          optional
        />

        <button
          type="submit"
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
        >
          {submitting ? "Applying..." : "Apply adjustment"}
        </button>
      </form>
    </section>
  );
}
