import { useState, type FormEvent } from "react";
import { Link, Navigate, useLocation, useNavigate } from "react-router-dom";

import { ApiError } from "../api/errors";
import type { RegisterInput } from "../api/types";
import { useAuth } from "../auth/useAuth";
import { resolvePostAuthRedirect } from "../auth/redirect";
import {
  fieldErrorsFromDetails,
  hasErrors,
  validateRegisterForm,
  type RegisterField,
  type RegisterFieldErrors,
  type RegisterFormValues,
} from "../auth/validation";
import { AuthFormField } from "../components/auth/AuthFormField";

const registerFields: readonly RegisterField[] = ["full_name", "email", "phone", "password"];

export function RegisterPage() {
  const { status, register } = useAuth();
  const location = useLocation();
  const redirectState = location.state as unknown;
  const navigate = useNavigate();
  const [values, setValues] = useState<RegisterFormValues>({
    fullName: "",
    email: "",
    phone: "",
    password: "",
  });
  const [errors, setErrors] = useState<RegisterFieldErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  if (status === "initializing") {
    return (
      <section
        aria-live="polite"
        className="mx-auto max-w-md rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm"
      >
        <p className="text-sm font-medium text-slate-600">Checking your session...</p>
      </section>
    );
  }

  if (status === "authenticated") {
    return <Navigate to={resolvePostAuthRedirect(redirectState)} replace />;
  }

  const updateField = (field: RegisterField, value: string): void => {
    const valueKey = field === "full_name" ? "fullName" : field;
    setValues((current) => ({ ...current, [valueKey]: value }));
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

  const handleSubmit = async (event: FormEvent<HTMLFormElement>): Promise<void> => {
    event.preventDefault();
    setFormError(null);
    const validationErrors = validateRegisterForm(values);
    setErrors(validationErrors);
    if (hasErrors(validationErrors)) {
      return;
    }

    const input: RegisterInput = {
      email: values.email.trim(),
      password: values.password,
      full_name: values.fullName.trim(),
    };
    const phone = values.phone.trim();
    if (phone.length > 0) {
      input.phone = phone;
    }

    setSubmitting(true);
    try {
      await register(input);
      await navigate(resolvePostAuthRedirect(redirectState), { replace: true });
    } catch (error: unknown) {
      if (error instanceof ApiError) {
        const fieldErrors = fieldErrorsFromDetails(error.details, registerFields);
        if (hasErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else if (error.code === "conflict") {
          setFormError("An account with this email already exists.");
        } else {
          setFormError(error.message);
        }
      } else {
        setFormError("Unable to create your account. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <section className="mx-auto max-w-md">
      <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Get started</p>
        <h1 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">Create your account</h1>
        <p className="mt-3 text-sm leading-6 text-slate-600">
          Save your details, manage your cart, and follow every order.
        </p>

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
            id="register-full-name"
            label="Full name"
            type="text"
            value={values.fullName}
            onChange={(value) => updateField("full_name", value)}
            autoComplete="name"
            required
            disabled={submitting}
            error={errors.full_name}
            hint={undefined}
          />
          <AuthFormField
            id="register-email"
            label="Email address"
            type="email"
            value={values.email}
            onChange={(value) => updateField("email", value)}
            autoComplete="email"
            required
            disabled={submitting}
            error={errors.email}
            hint={undefined}
          />
          <AuthFormField
            id="register-phone"
            label="Phone number"
            type="tel"
            value={values.phone}
            onChange={(value) => updateField("phone", value)}
            autoComplete="tel"
            required={false}
            disabled={submitting}
            error={errors.phone}
            hint={undefined}
          />
          <AuthFormField
            id="register-password"
            label="Password"
            type="password"
            value={values.password}
            onChange={(value) => updateField("password", value)}
            autoComplete="new-password"
            required
            disabled={submitting}
            error={errors.password}
            hint="Use between 8 and 128 characters."
          />

          <button
            type="submit"
            disabled={submitting}
            className="inline-flex w-full items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500"
          >
            {submitting ? "Creating account..." : "Create account"}
          </button>
        </form>

        <p className="mt-6 text-center text-sm text-slate-600">
          Already have an account?{" "}
          <Link to="/login" state={redirectState} className="font-semibold text-brand-700 hover:text-brand-800">
            Sign in
          </Link>
        </p>
      </div>
    </section>
  );
}
