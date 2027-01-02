import { useState, type FormEvent } from "react";

import { ApiError } from "../../api/errors";
import type { UpdateUserInput, User } from "../../api/types";
import { formatUserRole } from "../../customers/format";
import {
  buildCustomerUpdateInput,
  customerFieldErrorsFromDetails,
  customerToFormValues,
  hasCustomerFormErrors,
  validateCustomerForm,
  type CustomerField,
  type CustomerFormErrors,
  type CustomerFormValues,
} from "../../customers/customerValidation";
import { userRoleOptions } from "../../customers/customerQuery";
import {
  CheckboxField,
  SelectField,
  TextField,
  type SelectOption,
} from "../ui/FormControls";

interface CustomerAccountFormProps {
  user: User;
  isSelf: boolean;
  onSubmit: (input: UpdateUserInput) => Promise<User>;
}

export function CustomerAccountForm({ user, isSelf, onSubmit }: CustomerAccountFormProps) {
  const [values, setValues] = useState<CustomerFormValues>(() => customerToFormValues(user));
  const [errors, setErrors] = useState<CustomerFormErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  const clearFieldError = (field: CustomerField): void => {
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

  const updateTextField = (field: "email" | "full_name" | "phone", value: string): void => {
    setValues((current) => ({ ...current, [field]: value }));
    clearFieldError(field);
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateCustomerForm(values, { isSelf });
    setErrors(validationErrors);
    if (hasCustomerFormErrors(validationErrors)) {
      return;
    }

    const input = buildCustomerUpdateInput(user, values);
    if (Object.keys(input).length === 0) {
      setFormError("Change at least one field before saving.");
      return;
    }

    setSubmitting(true);
    try {
      const updated = await onSubmit(input);
      setValues(customerToFormValues(updated));
      setErrors({});
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = customerFieldErrorsFromDetails(caught.details);
        if (hasCustomerFormErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to save this account. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  const roleOptions: SelectOption[] = userRoleOptions.map((option) => ({
    value: option.value,
    label: option.label,
  }));

  return (
    <form
      aria-label="Customer account form"
      noValidate
      onSubmit={(event) => {
        void handleSubmit(event);
      }}
      className="space-y-5 rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
    >
      <div>
        <h2 className="text-lg font-semibold text-slate-900">Account management</h2>
        <p className="mt-1 text-sm text-slate-500">
          Update contact details, assign a role, or change whether this account can sign in.
        </p>
      </div>

      {isSelf && (
        <div className="rounded-xl border border-sky-200 bg-sky-50 px-4 py-3 text-sm text-sky-900">
          You are editing your own administrator account. Your role and account status cannot be
          changed.
        </div>
      )}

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
          id="customer-full-name"
          label="Full name"
          value={values.full_name}
          onChange={(value) => {
            updateTextField("full_name", value);
          }}
          error={errors.full_name}
          maxLength={150}
          autoComplete="off"
          disabled={submitting}
        />
        <TextField
          id="customer-email"
          label="Email address"
          type="text"
          inputMode="text"
          value={values.email}
          onChange={(value) => {
            updateTextField("email", value);
          }}
          error={errors.email}
          maxLength={254}
          autoComplete="off"
          disabled={submitting}
        />
        <TextField
          id="customer-phone"
          label="Phone"
          type="tel"
          value={values.phone}
          onChange={(value) => {
            updateTextField("phone", value);
          }}
          error={errors.phone}
          maxLength={30}
          autoComplete="off"
          placeholder="+628123456789"
          hint="Leave blank to clear the stored phone number."
          disabled={submitting}
          optional
        />
        <SelectField
          id="customer-role"
          label="Role"
          value={values.role}
          onChange={(value) => {
            setValues((current) => ({
              ...current,
              role: value === "admin" ? "admin" : "customer",
            }));
            clearFieldError("role");
          }}
          options={roleOptions}
          error={errors.role}
          hint={
            isSelf
              ? "Your own administrator role is locked for safety."
              : `Current role: ${formatUserRole(values.role)}.`
          }
          disabled={submitting || isSelf}
        />
        <div className="md:col-span-2">
          <CheckboxField
            id="customer-active"
            label="Account active"
            checked={values.is_active}
            onChange={(checked) => {
              setValues((current) => ({ ...current, is_active: checked }));
              clearFieldError("is_active");
            }}
            hint={
              isSelf
                ? "You cannot deactivate your own account."
                : "Inactive accounts cannot sign in or start new sessions."
            }
            disabled={submitting || isSelf}
          />
          {errors.is_active !== undefined && (
            <p className="mt-1 pl-7 text-sm text-rose-700">{errors.is_active}</p>
          )}
        </div>
      </div>

      <div className="flex flex-wrap items-center gap-3">
        <button
          type="submit"
          disabled={submitting}
          className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
        >
          {submitting ? "Saving..." : "Save changes"}
        </button>
      </div>
    </form>
  );
}
