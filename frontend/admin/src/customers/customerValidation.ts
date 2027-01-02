import type {
  ApiErrorDetail,
  UpdateUserInput,
  User,
  UserRole,
} from "../api/types";
import { isValidEmail } from "../auth/validation";

export interface CustomerFormValues {
  email: string;
  full_name: string;
  phone: string;
  role: UserRole;
  is_active: boolean;
}

export type CustomerField = "email" | "full_name" | "phone" | "role" | "is_active";

export type CustomerFormErrors = Partial<Record<CustomerField, string>>;

export interface CustomerValidationOptions {
  isSelf: boolean;
}

const customerFields: readonly CustomerField[] = [
  "email",
  "full_name",
  "phone",
  "role",
  "is_active",
];

const phoneAllowedCharacters = /^[0-9+\-() ]+$/u;

export function customerToFormValues(user: User): CustomerFormValues {
  return {
    email: user.email,
    full_name: user.full_name,
    phone: user.phone ?? "",
    role: user.role,
    is_active: user.is_active,
  };
}

export function validateCustomerForm(
  values: CustomerFormValues,
  options: CustomerValidationOptions,
): CustomerFormErrors {
  const errors: CustomerFormErrors = {};
  const email = values.email.trim();
  if (!isValidEmail(email)) {
    errors.email = "Enter a valid email address.";
  }

  const fullName = values.full_name.trim();
  if (fullName.length === 0 || fullName.length > 150) {
    errors.full_name = "Enter a full name of 1 to 150 characters.";
  }

  const phone = values.phone.trim();
  if (
    phone.length > 0 &&
    (phone.length > 30 || !phoneAllowedCharacters.test(phone) || !/[0-9]/u.test(phone))
  ) {
    errors.phone = "Enter a valid phone number with at most 30 characters.";
  }

  if (options.isSelf && values.role !== "admin") {
    errors.role = "You cannot change your own administrator role.";
  }
  if (options.isSelf && !values.is_active) {
    errors.is_active = "You cannot deactivate your own account.";
  }

  return errors;
}

export function hasCustomerFormErrors(errors: CustomerFormErrors): boolean {
  return Object.keys(errors).length > 0;
}

export function buildCustomerUpdateInput(
  original: User,
  values: CustomerFormValues,
): UpdateUserInput {
  const input: UpdateUserInput = {};
  const email = values.email.trim().toLowerCase();
  if (email !== original.email) {
    input.email = email;
  }

  const fullName = values.full_name.trim();
  if (fullName !== original.full_name) {
    input.full_name = fullName;
  }

  const phone = values.phone.trim();
  const normalizedPhone = phone.length > 0 ? phone : null;
  if (normalizedPhone !== original.phone) {
    input.phone = normalizedPhone;
  }

  if (values.role !== original.role) {
    input.role = values.role;
  }
  if (values.is_active !== original.is_active) {
    input.is_active = values.is_active;
  }
  return input;
}

export function customerFieldErrorsFromDetails(
  details: readonly ApiErrorDetail[],
): CustomerFormErrors {
  const errors: CustomerFormErrors = {};
  for (const detail of details) {
    const field = customerFields.find((candidate) => candidate === detail.field);
    if (field !== undefined) {
      errors[field] = detail.message;
    }
  }
  return errors;
}
