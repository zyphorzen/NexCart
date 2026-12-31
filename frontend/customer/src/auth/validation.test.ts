import { describe, expect, it } from "vitest";

import {
  fieldErrorsFromDetails,
  hasErrors,
  isValidEmail,
  isValidPhone,
  validateLoginForm,
  validateRegisterForm,
} from "./validation";

describe("auth validation", () => {
  it("matches the backend email and phone rules", () => {
    expect(isValidEmail(" Buyer@Example.COM ")).toBe(true);
    expect(isValidEmail("first.last+tag@sub.example.co")).toBe(true);
    expect(isValidEmail("invalid")).toBe(false);
    expect(isValidEmail("user@example.c")).toBe(false);
    expect(isValidEmail("a..b@example.com")).toBe(false);
    expect(isValidEmail("@example.com")).toBe(false);
    expect(isValidEmail("user@example.com.")).toBe(false);

    expect(isValidPhone("+1 (555) 123-4567")).toBe(true);
    expect(isValidPhone("12345")).toBe(true);
    expect(isValidPhone("++++")).toBe(false);
    expect(isValidPhone("555-CALL")).toBe(false);
    expect(isValidPhone("1".repeat(31))).toBe(false);
  });

  it("validates login and registration form values", () => {
    expect(validateLoginForm({ email: "", password: "" })).toEqual({
      email: "Enter a valid email address.",
      password: "Enter your password.",
    });
    expect(validateLoginForm({ email: "buyer@example.com", password: "secret-pass" })).toEqual({});

    expect(
      validateRegisterForm({
        fullName: "   ",
        email: "bad",
        phone: "abc",
        password: "short",
      }),
    ).toEqual({
      full_name: "Enter your full name.",
      email: "Enter a valid email address.",
      phone: "Enter a valid phone number.",
      password: "Password must be between 8 and 128 characters.",
    });
    expect(
      validateRegisterForm({
        fullName: "Budi Buyer",
        email: "buyer@example.com",
        phone: "",
        password: "secret-pass",
      }),
    ).toEqual({});
  });

  it("maps known API field details and detects error presence", () => {
    const fieldErrors = fieldErrorsFromDetails(
      [
        { field: "email", message: "must be a valid email address" },
        { field: "unknown", message: "ignored" },
      ],
      ["email", "password"] as const,
    );
    expect(fieldErrors).toEqual({ email: "must be a valid email address" });
    expect(hasErrors(fieldErrors)).toBe(true);
    expect(hasErrors({})).toBe(false);
  });
});
