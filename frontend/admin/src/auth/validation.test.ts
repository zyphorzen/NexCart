import { describe, expect, it } from "vitest";

import {
  fieldErrorsFromDetails,
  hasErrors,
  isValidEmail,
  validateLoginForm,
} from "./validation";

describe("admin auth validation", () => {
  it("matches the backend email rules", () => {
    expect(isValidEmail(" admin@nexcart.test ")).toBe(true);
    expect(isValidEmail("first.last+tag@sub.example.co")).toBe(true);
    expect(isValidEmail("invalid")).toBe(false);
    expect(isValidEmail("admin@example.c")).toBe(false);
    expect(isValidEmail("a..b@example.com")).toBe(false);
    expect(isValidEmail("@example.com")).toBe(false);
    expect(isValidEmail("admin@example.com.")).toBe(false);
  });

  it("validates login form values", () => {
    expect(validateLoginForm({ email: "", password: "" })).toEqual({
      email: "Enter a valid email address.",
      password: "Enter your password.",
    });
    expect(validateLoginForm({ email: "admin@nexcart.test", password: "secret-pass" })).toEqual({});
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
