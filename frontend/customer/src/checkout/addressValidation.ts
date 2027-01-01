import type { Address, ApiErrorDetail, CreateAddressInput } from "../api/types";
import { fieldErrorsFromDetails, isValidPhone } from "../auth/validation";

export interface AddressFormValues {
  label: string;
  recipient_name: string;
  phone: string;
  address_line_1: string;
  address_line_2: string;
  city: string;
  state: string;
  postal_code: string;
  country_code: string;
  is_default: boolean;
}

export type AddressField = keyof AddressFormValues;

export type AddressFieldErrors = Partial<Record<AddressField, string>>;

export const addressFields: readonly AddressField[] = [
  "label",
  "recipient_name",
  "phone",
  "address_line_1",
  "address_line_2",
  "city",
  "state",
  "postal_code",
  "country_code",
  "is_default",
];

export const emptyAddressFormValues: AddressFormValues = {
  label: "Home",
  recipient_name: "",
  phone: "",
  address_line_1: "",
  address_line_2: "",
  city: "",
  state: "",
  postal_code: "",
  country_code: "",
  is_default: false,
};

const countryCodePattern = /^[A-Za-z]{2}$/u;

export function validateAddressForm(values: AddressFormValues): AddressFieldErrors {
  const errors: AddressFieldErrors = {};
  const label = values.label.trim();
  if (label.length === 0 || label.length > 50) {
    errors.label = "Enter a label of 1 to 50 characters.";
  }
  const recipientName = values.recipient_name.trim();
  if (recipientName.length === 0 || recipientName.length > 150) {
    errors.recipient_name = "Enter a recipient name of 1 to 150 characters.";
  }
  const phone = values.phone.trim();
  if (!isValidPhone(phone)) {
    errors.phone = "Enter a valid phone number.";
  }
  const addressLine1 = values.address_line_1.trim();
  if (addressLine1.length === 0 || addressLine1.length > 255) {
    errors.address_line_1 = "Enter an address line of 1 to 255 characters.";
  }
  if (values.address_line_2.trim().length > 255) {
    errors.address_line_2 = "Address line 2 must be 255 characters or fewer.";
  }
  const city = values.city.trim();
  if (city.length === 0 || city.length > 100) {
    errors.city = "Enter a city of 1 to 100 characters.";
  }
  if (values.state.trim().length > 100) {
    errors.state = "State must be 100 characters or fewer.";
  }
  const postalCode = values.postal_code.trim();
  if (postalCode.length === 0 || postalCode.length > 20) {
    errors.postal_code = "Enter a postal code of 1 to 20 characters.";
  }
  const countryCode = values.country_code.trim();
  if (!countryCodePattern.test(countryCode)) {
    errors.country_code = "Enter a two-letter country code.";
  }
  return errors;
}

export function toCreateAddressInput(values: AddressFormValues): CreateAddressInput {
  const input: CreateAddressInput = {
    label: values.label.trim(),
    recipient_name: values.recipient_name.trim(),
    phone: values.phone.trim(),
    address_line_1: values.address_line_1.trim(),
    city: values.city.trim(),
    postal_code: values.postal_code.trim(),
    country_code: values.country_code.trim().toUpperCase(),
    is_default: values.is_default,
  };
  const addressLine2 = values.address_line_2.trim();
  if (addressLine2.length > 0) {
    input.address_line_2 = addressLine2;
  }
  const state = values.state.trim();
  if (state.length > 0) {
    input.state = state;
  }
  return input;
}

export function addressToFormValues(address: Address): AddressFormValues {
  return {
    label: address.label,
    recipient_name: address.recipient_name,
    phone: address.phone,
    address_line_1: address.address_line_1,
    address_line_2: address.address_line_2 ?? "",
    city: address.city,
    state: address.state ?? "",
    postal_code: address.postal_code,
    country_code: address.country_code,
    is_default: address.is_default,
  };
}

export function toUpdateAddressInput(values: AddressFormValues): CreateAddressInput {
  const addressLine2 = values.address_line_2.trim();
  const state = values.state.trim();
  return {
    label: values.label.trim(),
    recipient_name: values.recipient_name.trim(),
    phone: values.phone.trim(),
    address_line_1: values.address_line_1.trim(),
    address_line_2: addressLine2.length > 0 ? addressLine2 : null,
    city: values.city.trim(),
    state: state.length > 0 ? state : null,
    postal_code: values.postal_code.trim(),
    country_code: values.country_code.trim().toUpperCase(),
    is_default: values.is_default,
  };
}

export function addressFieldErrorsFromDetails(details: readonly ApiErrorDetail[]): AddressFieldErrors {
  return fieldErrorsFromDetails(details, addressFields);
}

export function hasAddressErrors(errors: AddressFieldErrors): boolean {
  return Object.keys(errors).length > 0;
}
