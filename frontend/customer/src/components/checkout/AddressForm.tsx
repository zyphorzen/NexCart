import { useState, type FormEvent } from "react";

import { ApiError } from "../../api/errors";
import type { CreateAddressInput } from "../../api/types";
import {
  addressFieldErrorsFromDetails,
  emptyAddressFormValues,
  hasAddressErrors,
  toCreateAddressInput,
  validateAddressForm,
  type AddressField,
  type AddressFieldErrors,
  type AddressFormValues,
} from "../../checkout/addressValidation";

interface AddressFormProps {
  onSubmit: (input: CreateAddressInput) => Promise<void>;
  onCancel?: (() => void) | undefined;
  submitLabel: string;
  initialValues?: AddressFormValues | undefined;
  buildInput?: ((values: AddressFormValues) => CreateAddressInput) | undefined;
}

interface AddressTextFieldProps {
  id: string;
  label: string;
  value: string;
  onChange: (value: string) => void;
  autoComplete: string;
  error: string | undefined;
  disabled: boolean;
  optional?: boolean;
  type?: "text" | "tel";
  inputMode?: "text" | "numeric" | "tel";
  maxLength?: number;
}

function AddressTextField({
  id,
  label,
  value,
  onChange,
  autoComplete,
  error,
  disabled,
  optional = false,
  type = "text",
  inputMode,
  maxLength,
}: AddressTextFieldProps) {
  const errorId = error === undefined ? undefined : `${id}-error`;

  return (
    <div className="space-y-1.5">
      <label htmlFor={id} className="block text-sm font-medium text-slate-800">
        {label}
        {optional && <span className="ml-1 text-xs font-normal text-slate-500">(optional)</span>}
      </label>
      <input
        id={id}
        name={id}
        type={type}
        value={value}
        onChange={(event) => {
          onChange(event.target.value);
        }}
        autoComplete={autoComplete}
        disabled={disabled}
        inputMode={inputMode}
        maxLength={maxLength}
        aria-invalid={error !== undefined}
        aria-describedby={errorId}
        className={`block w-full rounded-xl border px-3.5 py-2.5 text-sm text-slate-900 shadow-sm transition-colors placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none disabled:cursor-not-allowed disabled:bg-slate-100 disabled:text-slate-500 ${
          error === undefined ? "border-slate-300 bg-white" : "border-rose-500 bg-rose-50/40"
        }`}
      />
      {error !== undefined && (
        <p id={errorId} className="text-sm text-rose-700">
          {error}
        </p>
      )}
    </div>
  );
}

export function AddressForm({
  onSubmit,
  onCancel,
  submitLabel,
  initialValues,
  buildInput,
}: AddressFormProps) {
  const [values, setValues] = useState<AddressFormValues>(initialValues ?? emptyAddressFormValues);
  const [errors, setErrors] = useState<AddressFieldErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  const clearFieldError = (field: AddressField): void => {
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

  const updateTextField = (field: Exclude<AddressField, "is_default">, value: string): void => {
    setValues((current) => ({ ...current, [field]: value }));
    clearFieldError(field);
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateAddressForm(values);
    setErrors(validationErrors);
    if (hasAddressErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      const input = (buildInput ?? toCreateAddressInput)(values);
      await onSubmit(input);
      setValues(initialValues ?? emptyAddressFormValues);
      setErrors({});
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = addressFieldErrorsFromDetails(caught.details);
        if (hasAddressErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to save this address. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <form
      noValidate
      onSubmit={(event) => {
        void handleSubmit(event);
      }}
      className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
    >
      {formError !== null && (
        <div
          role="alert"
          className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
        >
          {formError}
        </div>
      )}

      <div className="grid gap-4 sm:grid-cols-2">
        <AddressTextField
          id="address-label"
          label="Label"
          value={values.label}
          onChange={(value) => {
            updateTextField("label", value);
          }}
          autoComplete="off"
          error={errors.label}
          disabled={submitting}
        />
        <AddressTextField
          id="address-recipient-name"
          label="Recipient name"
          value={values.recipient_name}
          onChange={(value) => {
            updateTextField("recipient_name", value);
          }}
          autoComplete="name"
          error={errors.recipient_name}
          disabled={submitting}
        />
        <AddressTextField
          id="address-phone"
          label="Phone number"
          type="tel"
          inputMode="tel"
          value={values.phone}
          onChange={(value) => {
            updateTextField("phone", value);
          }}
          autoComplete="tel"
          error={errors.phone}
          disabled={submitting}
        />
        <AddressTextField
          id="address-line-1"
          label="Address line 1"
          value={values.address_line_1}
          onChange={(value) => {
            updateTextField("address_line_1", value);
          }}
          autoComplete="address-line1"
          error={errors.address_line_1}
          disabled={submitting}
        />
        <AddressTextField
          id="address-line-2"
          label="Address line 2"
          value={values.address_line_2}
          onChange={(value) => {
            updateTextField("address_line_2", value);
          }}
          autoComplete="address-line2"
          error={errors.address_line_2}
          disabled={submitting}
          optional
        />
        <AddressTextField
          id="address-city"
          label="City"
          value={values.city}
          onChange={(value) => {
            updateTextField("city", value);
          }}
          autoComplete="address-level2"
          error={errors.city}
          disabled={submitting}
        />
        <AddressTextField
          id="address-state"
          label="State"
          value={values.state}
          onChange={(value) => {
            updateTextField("state", value);
          }}
          autoComplete="address-level1"
          error={errors.state}
          disabled={submitting}
          optional
        />
        <AddressTextField
          id="address-postal-code"
          label="Postal code"
          value={values.postal_code}
          onChange={(value) => {
            updateTextField("postal_code", value);
          }}
          autoComplete="postal-code"
          error={errors.postal_code}
          disabled={submitting}
        />
        <AddressTextField
          id="address-country-code"
          label="Country code"
          value={values.country_code}
          onChange={(value) => {
            updateTextField("country_code", value.toUpperCase());
          }}
          autoComplete="country"
          error={errors.country_code}
          disabled={submitting}
          maxLength={2}
        />
      </div>

      <div className="flex items-start gap-3">
        <input
          id="address-default"
          name="address-default"
          type="checkbox"
          checked={values.is_default}
          onChange={(event) => {
            setValues((current) => ({ ...current, is_default: event.target.checked }));
            clearFieldError("is_default");
          }}
          disabled={submitting}
          className="mt-0.5 size-4 rounded border-slate-300 text-brand-600 focus:ring-brand-500"
        />
        <label htmlFor="address-default" className="text-sm text-slate-700">
          Set as default address
        </label>
      </div>

      <div className="flex flex-wrap gap-3">
        <button
          type="submit"
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
        >
          {submitting ? "Saving address..." : submitLabel}
        </button>
        {onCancel !== undefined && (
          <button
            type="button"
            onClick={onCancel}
            disabled={submitting}
            className="inline-flex items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
          >
            Cancel
          </button>
        )}
      </div>
    </form>
  );
}
