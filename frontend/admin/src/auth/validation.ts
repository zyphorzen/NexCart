import type { ApiErrorDetail } from "../api/types";

export interface LoginFormValues {
  email: string;
  password: string;
}

export type LoginField = "email" | "password";
export type LoginFieldErrors = Partial<Record<LoginField, string>>;

const emailLocalCharacters = /^[A-Za-z0-9.!#$%&'*+/=?^_`{|}~-]+$/u;
const domainLabelCharacters = /^[A-Za-z0-9-]+$/u;
const alphabeticDomainLabel = /^[A-Za-z]+$/u;

export function isValidEmail(value: string): boolean {
  const email = value.trim();
  if (email.length === 0 || email.length > 254) {
    return false;
  }
  const at = email.indexOf("@");
  if (at <= 0 || at === email.length - 1 || email.indexOf("@", at + 1) !== -1) {
    return false;
  }
  const local = email.slice(0, at);
  const domain = email.slice(at + 1);
  if (
    local.length > 64 ||
    local.startsWith(".") ||
    local.endsWith(".") ||
    local.includes("..") ||
    !emailLocalCharacters.test(local)
  ) {
    return false;
  }
  if (domain.startsWith(".") || domain.endsWith(".")) {
    return false;
  }
  const labels = domain.split(".");
  return labels.every((label, index) => {
    if (
      label.length === 0 ||
      label.length > 63 ||
      label.startsWith("-") ||
      label.endsWith("-") ||
      !domainLabelCharacters.test(label)
    ) {
      return false;
    }
    if (index === labels.length - 1) {
      return label.length >= 2 && alphabeticDomainLabel.test(label);
    }
    return true;
  });
}

export function validateLoginForm(values: LoginFormValues): LoginFieldErrors {
  const errors: LoginFieldErrors = {};
  if (!isValidEmail(values.email)) {
    errors.email = "Enter a valid email address.";
  }
  if (values.password.length === 0) {
    errors.password = "Enter your password.";
  }
  return errors;
}

export function fieldErrorsFromDetails<Field extends string>(
  details: readonly ApiErrorDetail[],
  fields: readonly Field[],
): Partial<Record<Field, string>> {
  const errors: Partial<Record<Field, string>> = {};
  for (const detail of details) {
    const field = fields.find((candidate) => candidate === detail.field);
    if (field !== undefined) {
      errors[field] = detail.message;
    }
  }
  return errors;
}

export function hasErrors(errors: Partial<Record<string, string>>): boolean {
  return Object.keys(errors).length > 0;
}
