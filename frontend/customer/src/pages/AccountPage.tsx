import { useState, type FormEvent } from "react";

import {
  hasProfileErrors,
  profileFieldErrorsFromDetails,
  profileToFormValues,
  toUpdateProfileInput,
  validateProfileForm,
  type ProfileField,
  type ProfileFieldErrors,
  type ProfileFormValues,
} from "../account/profileValidation";
import { ApiError } from "../api/errors";
import { updateProfile } from "../api/users";
import { useAuth } from "../auth/useAuth";
import { AuthFormField } from "../components/auth/AuthFormField";
import { LogoutButton } from "../components/auth/LogoutButton";

const emptyProfileValues: ProfileFormValues = {
  full_name: "",
  email: "",
  phone: "",
};

export function AccountPage() {
  const { user, updateUser } = useAuth();
  const [values, setValues] = useState<ProfileFormValues>(() =>
    user === null ? emptyProfileValues : profileToFormValues(user),
  );
  const [errors, setErrors] = useState<ProfileFieldErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [saved, setSaved] = useState(false);
  const [submitting, setSubmitting] = useState(false);

  if (user === null) {
    return null;
  }

  const updateField = (field: ProfileField, value: string): void => {
    setValues((current) => ({ ...current, [field]: value }));
    setFormError(null);
    setSaved(false);
    setErrors((current) => {
      if (current[field] === undefined) {
        return current;
      }
      const next = { ...current };
      delete next[field];
      return next;
    });
  };

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    setSaved(false);
    const validationErrors = validateProfileForm(values);
    setErrors(validationErrors);
    if (hasProfileErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      const response = await updateProfile(toUpdateProfileInput(values));
      updateUser(response.data);
      setValues(profileToFormValues(response.data));
      setErrors({});
      setSaved(true);
    } catch (caught: unknown) {
      if (caught instanceof ApiError) {
        const fieldErrors = profileFieldErrorsFromDetails(caught.details);
        if (hasProfileErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else if (caught.code === "conflict") {
          setFormError("An account with this email already exists.");
        } else {
          setFormError(caught.message);
        }
      } else {
        setFormError("Unable to update your profile. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <div className="grid gap-6 lg:grid-cols-[minmax(0,1fr)_18rem] lg:items-start">
      <section className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm">
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Profile</p>
        <h2 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">
          Welcome, {user.full_name}
        </h2>
        <p className="mt-2 text-sm leading-6 text-slate-600">
          Keep your contact details up to date so order updates reach the right place.
        </p>

        {saved && (
          <div
            role="status"
            className="mt-5 rounded-xl border border-emerald-200 bg-emerald-50 px-4 py-3 text-sm text-emerald-800"
          >
            Your profile has been updated.
          </div>
        )}

        {formError !== null && (
          <div
            role="alert"
            className="mt-5 rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
          >
            {formError}
          </div>
        )}

        <form
          noValidate
          onSubmit={(event) => {
            void handleSubmit(event);
          }}
          className="mt-6 space-y-5"
        >
          <AuthFormField
            id="profile-full-name"
            label="Full name"
            type="text"
            value={values.full_name}
            onChange={(value) => {
              updateField("full_name", value);
            }}
            autoComplete="name"
            required
            disabled={submitting}
            error={errors.full_name}
            hint={undefined}
          />
          <AuthFormField
            id="profile-email"
            label="Email address"
            type="email"
            value={values.email}
            onChange={(value) => {
              updateField("email", value);
            }}
            autoComplete="email"
            required
            disabled={submitting}
            error={errors.email}
            hint={undefined}
          />
          <AuthFormField
            id="profile-phone"
            label="Phone number"
            type="tel"
            value={values.phone}
            onChange={(value) => {
              updateField("phone", value);
            }}
            autoComplete="tel"
            required={false}
            disabled={submitting}
            error={errors.phone}
            hint="Leave blank to remove your phone number."
          />

          <button
            type="submit"
            disabled={submitting}
            className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
          >
            {submitting ? "Saving profile..." : "Save profile"}
          </button>
        </form>
      </section>

      <aside className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm">
        <div>
          <h2 className="text-base font-semibold text-slate-900">Account details</h2>
          <p className="mt-1 text-sm text-slate-600">Signed in as {user.email}.</p>
        </div>
        <dl className="space-y-3 text-sm">
          <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
            <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Account type</dt>
            <dd className="mt-1 font-medium capitalize text-slate-900">{user.role}</dd>
          </div>
          <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
            <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Phone number</dt>
            <dd className="mt-1 font-medium break-all text-slate-900">{user.phone ?? "Not provided"}</dd>
          </div>
        </dl>
        <LogoutButton variant="primary" />
      </aside>
    </div>
  );
}
