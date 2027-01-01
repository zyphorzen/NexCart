import { describe, expect, it } from "vitest";

import {
  addressFieldErrorsFromDetails,
  emptyAddressFormValues,
  hasAddressErrors,
  toCreateAddressInput,
  validateAddressForm,
} from "./addressValidation";

describe("address form validation", () => {
  it("reports missing required fields", () => {
    const errors = validateAddressForm(emptyAddressFormValues);
    expect(errors).toEqual({
      recipient_name: "Enter a recipient name of 1 to 150 characters.",
      phone: "Enter a valid phone number.",
      address_line_1: "Enter an address line of 1 to 255 characters.",
      city: "Enter a city of 1 to 100 characters.",
      postal_code: "Enter a postal code of 1 to 20 characters.",
      country_code: "Enter a two-letter country code.",
    });
    expect(hasAddressErrors(errors)).toBe(true);
  });

  it("validates and normalizes complete address input", () => {
    const values = {
      label: "  Warehouse  ",
      recipient_name: "  Budi Buyer ",
      phone: " +1 (555) 0100 ",
      address_line_1: " 123 Market Street ",
      address_line_2: "   ",
      city: " San Francisco ",
      state: " CA ",
      postal_code: " 94105 ",
      country_code: " us ",
      is_default: true,
    };
    expect(validateAddressForm(values)).toEqual({});
    expect(toCreateAddressInput(values)).toEqual({
      label: "Warehouse",
      recipient_name: "Budi Buyer",
      phone: "+1 (555) 0100",
      address_line_1: "123 Market Street",
      city: "San Francisco",
      state: "CA",
      postal_code: "94105",
      country_code: "US",
      is_default: true,
    });
  });

  it("maps API field details to address fields", () => {
    const errors = addressFieldErrorsFromDetails([
      { field: "postal_code", message: "must be between 1 and 20 characters" },
      { field: "unknown", message: "ignored" },
    ]);
    expect(errors).toEqual({ postal_code: "must be between 1 and 20 characters" });
    expect(hasAddressErrors(errors)).toBe(true);
    expect(hasAddressErrors({})).toBe(false);
  });
});
