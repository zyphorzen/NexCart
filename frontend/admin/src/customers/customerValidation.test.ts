import { describe, expect, it } from "vitest";

import type { User } from "../api/types";
import {
  buildCustomerUpdateInput,
  customerFieldErrorsFromDetails,
  customerToFormValues,
  hasCustomerFormErrors,
  validateCustomerForm,
  type CustomerFormValues,
} from "./customerValidation";

const timestamp = "2026-01-01T00:00:00Z";

const customer: User = {
  id: 7,
  email: "budi@example.com",
  full_name: "Budi Buyer",
  phone: "+628123456789",
  role: "customer",
  is_active: true,
  email_verified_at: null,
  created_at: timestamp,
  updated_at: timestamp,
};

const validValues: CustomerFormValues = {
  email: "budi@example.com",
  full_name: "Budi Buyer",
  phone: "+628123456789",
  role: "customer",
  is_active: true,
};

describe("admin customer validation helpers", () => {
  it("maps users to form values and handles missing phone numbers", () => {
    expect(customerToFormValues(customer)).toEqual(validValues);
    expect(customerToFormValues({ ...customer, phone: null }).phone).toBe("");
  });

  it("accepts valid customer details and optional phone numbers", () => {
    expect(validateCustomerForm(validValues, { isSelf: false })).toEqual({});
    expect(
      validateCustomerForm({ ...validValues, phone: "  " }, { isSelf: false }),
    ).toEqual({});
    expect(
      validateCustomerForm(
        { ...validValues, role: "admin", is_active: false },
        { isSelf: false },
      ),
    ).toEqual({});
  });

  it("rejects invalid email, full name, and phone values", () => {
    const errors = validateCustomerForm(
      {
        email: "not-an-email",
        full_name: "   ",
        phone: "call-me",
        role: "customer",
        is_active: true,
      },
      { isSelf: false },
    );
    expect(errors.email).toBe("Enter a valid email address.");
    expect(errors.full_name).toBe("Enter a full name of 1 to 150 characters.");
    expect(errors.phone).toBe("Enter a valid phone number with at most 30 characters.");

    expect(
      validateCustomerForm({ ...validValues, phone: "+++" }, { isSelf: false }).phone,
    ).toBeDefined();
    expect(
      validateCustomerForm({ ...validValues, phone: "1".repeat(31) }, { isSelf: false }).phone,
    ).toBeDefined();
    expect(hasCustomerFormErrors(errors)).toBe(true);
  });

  it("protects administrators from changing their own role or activity", () => {
    const errors = validateCustomerForm(
      { ...validValues, role: "customer", is_active: false },
      { isSelf: true },
    );
    expect(errors.role).toBe("You cannot change your own administrator role.");
    expect(errors.is_active).toBe("You cannot deactivate your own account.");

    expect(
      validateCustomerForm(
        { ...validValues, role: "admin", is_active: true },
        { isSelf: true },
      ),
    ).toEqual({});
  });

  it("builds update inputs with only changed and normalized fields", () => {
    expect(buildCustomerUpdateInput(customer, validValues)).toEqual({});

    expect(
      buildCustomerUpdateInput(customer, {
        ...validValues,
        email: "  budi.new@example.com ",
        full_name: "Budi Santoso",
        phone: "  ",
        role: "admin",
        is_active: false,
      }),
    ).toEqual({
      email: "budi.new@example.com",
      full_name: "Budi Santoso",
      phone: null,
      role: "admin",
      is_active: false,
    });

    expect(
      buildCustomerUpdateInput(
        { ...customer, phone: null },
        { ...validValues, phone: "+628111111111" },
      ),
    ).toEqual({ phone: "+628111111111" });
  });

  it("maps backend field details to customer form errors", () => {
    expect(
      customerFieldErrorsFromDetails([
        { field: "email", message: "must be a valid email address" },
        { field: "role", message: "must be either customer or admin" },
        { field: "other", message: "ignored" },
      ]),
    ).toEqual({
      email: "must be a valid email address",
      role: "must be either customer or admin",
    });
  });
});
