import type { ApiErrorDetail, UpdateProfileInput, User } from "../api/types";
import { fieldErrorsFromDetails, isValidEmail, isValidPhone } from "../auth/validation";

export interface ProfileFormValues {
  full_name: string;
  email: string;
  phone: string;
}

export type ProfileField = keyof ProfileFormValues;

export type ProfileFieldErrors = Partial<Record<ProfileField, string>>;

const profileFields: readonly ProfileField[] = ["full_name", "email", "phone"];

export function validateProfileForm(values: ProfileFormValues): ProfileFieldErrors {
  const errors: ProfileFieldErrors = {};
  const fullName = values.full_name.trim();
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
  return errors;
}

export function profileToFormValues(user: User): ProfileFormValues {
  return {
    full_name: user.full_name,
    email: user.email,
    phone: user.phone ?? "",
  };
}

export function toUpdateProfileInput(values: ProfileFormValues): UpdateProfileInput {
  const phone = values.phone.trim();
  return {
    full_name: values.full_name.trim(),
    email: values.email.trim(),
    phone: phone.length > 0 ? phone : null,
  };
}

export function profileFieldErrorsFromDetails(details: readonly ApiErrorDetail[]): ProfileFieldErrors {
  return fieldErrorsFromDetails(details, profileFields);
}

export function hasProfileErrors(errors: ProfileFieldErrors): boolean {
  return Object.keys(errors).length > 0;
}
