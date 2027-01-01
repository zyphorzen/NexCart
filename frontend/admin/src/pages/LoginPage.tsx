import { useState, type FormEvent } from "react";
import { Navigate, useLocation, useNavigate } from "react-router-dom";

import { ApiError } from "../api/errors";
import { useAuth } from "../auth/useAuth";
import { resolvePostAuthRedirect } from "../auth/redirect";
import {
  fieldErrorsFromDetails,
  hasErrors,
  validateLoginForm,
  type LoginField,
  type LoginFieldErrors,
  type LoginFormValues,
} from "../auth/validation";
import { AuthFormField } from "../components/auth/AuthFormField";

const loginFields: readonly LoginField[] = ["email", "password"];

export function LoginPage() {
  const { status, login } = useAuth();
  const location = useLocation();
  const redirectState = location.state as unknown;
  const navigate = useNavigate();
  const [values, setValues] = useState<LoginFormValues>({ email: "", password: "" });
  const [errors, setErrors] = useState<LoginFieldErrors>({});
  const [formError, setFormError] = useState<string | null>(null);
  const [submitting, setSubmitting] = useState(false);

  if (status === "initializing") {
    return (
      <main className="flex min-h-screen items-center justify-center bg-slate-950 px-4">
        <section
          aria-live="polite"
          className="w-full max-w-md rounded-2xl border border-slate-800 bg-slate-900 p-8 text-center shadow-xl"
        >
          <p className="text-sm font-medium text-slate-300">Checking your admin session...</p>
        </section>
      </main>
    );
  }

  if (status === "authenticated") {
    return <Navigate to={resolvePostAuthRedirect(redirectState)} replace />;
  }

  const updateField = (field: LoginField, value: string): void => {
    setValues((current) => ({ ...current, [field]: value }));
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
    const validationErrors = validateLoginForm(values);
    setErrors(validationErrors);
    if (hasErrors(validationErrors)) {
      return;
    }

    setSubmitting(true);
    try {
      await login({ email: values.email.trim(), password: values.password });
      await navigate(resolvePostAuthRedirect(redirectState), { replace: true });
    } catch (error: unknown) {
      if (error instanceof ApiError) {
        const fieldErrors = fieldErrorsFromDetails(error.details, loginFields);
        if (hasErrors(fieldErrors)) {
          setErrors(fieldErrors);
        } else {
          setFormError(error.message);
        }
      } else {
        setFormError("Unable to sign in. Please try again.");
      }
    } finally {
      setSubmitting(false);
    }
  };

  return (
    <main className="flex min-h-screen items-center justify-center bg-slate-950 px-4 py-10">
      <section className="w-full max-w-md rounded-2xl border border-slate-800 bg-white p-6 shadow-2xl sm:p-8">
        <div className="flex items-center gap-3">
          <span
            aria-hidden="true"
            className="flex size-10 items-center justify-center rounded-xl bg-brand-600 text-lg font-bold text-white"
          >
            N
          </span>
          <div>
            <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">NexCart Admin</p>
            <h1 className="text-xl font-bold tracking-tight text-slate-900">Admin sign in</h1>
          </div>
        </div>
        <p className="mt-4 text-sm leading-6 text-slate-600">
          Sign in with an administrator account to manage the NexCart storefront and operations.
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
            id="admin-login-email"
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
            id="admin-login-password"
            label="Password"
            type="password"
            value={values.password}
            onChange={(value) => updateField("password", value)}
            autoComplete="current-password"
            required
            disabled={submitting}
            error={errors.password}
            hint={undefined}
          />

          <button
            type="submit"
            disabled={submitting}
            className="inline-flex w-full items-center justify-center rounded-xl bg-slate-900 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-slate-800 disabled:cursor-not-allowed disabled:bg-slate-600"
          >
            {submitting ? "Signing in..." : "Sign in"}
          </button>
        </form>
      </section>
    </main>
  );
}
