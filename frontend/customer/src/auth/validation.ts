import type { ApiErrorDetail } from "../api/types";

export interface LoginFormValues {
  email: string;
  password: string;
}

export interface RegisterFormValues {
  fullName: string;
  email: string;
  phone: string;
  password: string;
}

export type LoginField = "email" | "password";
export type RegisterField = "full_name" | "email" | "phone" | "password";
export type LoginFieldErrors = Partial<Record<LoginField, string>>;
export type RegisterFieldErrors = Partial<Record<RegisterField, string>>;

const emailLocalCharacters = /^[A-Za-z0-9.!#$%&'*+/=?^_`{|}~-]+$/u;
const domainLabelCharacters = /^[A-Za-z0-9-]+$/u;
const alphabeticDomainLabel = /^[A-Za-z]+$/u;
const phoneCharacters = /^[0-9+() -]+$/u;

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

export function isValidPhone(value: string): boolean {
  const phone = value.trim();
  if (phone.length === 0 || phone.length > 30 || !phoneCharacters.test(phone)) {
    return false;
  }
  return /[0-9]/u.test(phone);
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

export function validateRegisterForm(values: RegisterFormValues): RegisterFieldErrors {
  const errors: RegisterFieldErrors = {};
  const fullName = values.fullName.trim();
  if (fullName.length === 0) {
    errors.full_name = "Enter your full name.";
  } else if (fullName.length > 150) {
    errors.full_name = "Full name must be 150 characters or fewer.";
  }
  if (!isValidEmail(values.email)) {
    errors.email = "Enter a valid email address.";
  }
  const phone = values.phone.trim();
  if (phone.length > 0 && !isValidPhone(phone)) {
    errors.phone = "Enter a valid phone number.";
  }
  if (
    values.password.length < 8 ||
    values.password.length > 128 ||
    values.password.trim().length === 0
  ) {
    errors.password = "Password must be between 8 and 128 characters.";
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
