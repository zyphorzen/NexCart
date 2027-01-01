import { describe, expect, it } from "vitest";

import type { User } from "../api/types";
import {
  hasProfileErrors,
  profileFieldErrorsFromDetails,
  profileToFormValues,
  toUpdateProfileInput,
  validateProfileForm,
} from "./profileValidation";

const budi: User = {
  id: 7,
  email: "budi@example.com",
  full_name: "Budi Buyer",
  phone: "+1 555 0100",
  role: "customer",
  is_active: true,
  email_verified_at: null,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
};

describe("profile validation", () => {
  it("converts a user into form values and back into update input", () => {
    expect(profileToFormValues({ ...budi, phone: null })).toEqual({
      full_name: "Budi Buyer",
      email: "budi@example.com",
      phone: "",
    });
    expect(
      toUpdateProfileInput({
        full_name: "  Budi Santoso ",
        email: " budi@example.com ",
        phone: "   ",
      }),
    ).toEqual({
      full_name: "Budi Santoso",
      email: "budi@example.com",
      phone: null,
    });
    expect(
      toUpdateProfileInput({
        full_name: "Budi Santoso",
        email: "budi@example.com",
        phone: " +1 555 0199 ",
      }),
    ).toEqual({
      full_name: "Budi Santoso",
      email: "budi@example.com",
      phone: "+1 555 0199",
    });
  });

  it("validates required and optional profile fields", () => {
    expect(
      validateProfileForm({
        full_name: " ",
        email: "not-an-email",
        phone: "abc",
      }),
    ).toEqual({
      full_name: "Enter your full name.",
      email: "Enter a valid email address.",
      phone: "Enter a valid phone number.",
    });
    expect(
      validateProfileForm({
        full_name: "Budi Buyer",
        email: "budi@example.com",
        phone: "",
      }),
    ).toEqual({});
    expect(
      validateProfileForm({
        full_name: "x".repeat(151),
        email: "budi@example.com",
        phone: "",
      }),
    ).toEqual({
      full_name: "Full name must be 150 characters or fewer.",
    });
  });

  it("maps API field errors and detects whether errors exist", () => {
    const errors = profileFieldErrorsFromDetails([
      { field: "email", message: "must be a valid email address" },
      { field: "unknown", message: "ignored" },
    ]);
    expect(errors).toEqual({ email: "must be a valid email address" });
    expect(hasProfileErrors(errors)).toBe(true);
    expect(hasProfileErrors({})).toBe(false);
  });
});
