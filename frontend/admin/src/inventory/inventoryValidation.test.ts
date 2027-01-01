import { describe, expect, it } from "vitest";

import {
  adjustmentFieldErrorsFromDetails,
  buildAdjustmentInput,
  buildThresholdInput,
  hasAdjustmentFormErrors,
  hasThresholdFormErrors,
  parseWholeNumber,
  thresholdFieldErrorsFromDetails,
  validateAdjustmentForm,
  validateThresholdForm,
} from "./inventoryValidation";

describe("inventory validation helpers", () => {
  it("parses whole numbers and rejects malformed input", () => {
    expect(parseWholeNumber(" 42 ")).toBe(42);
    expect(parseWholeNumber("-7")).toBe(-7);
    expect(parseWholeNumber("0")).toBe(0);
    expect(parseWholeNumber("1.5")).toBeUndefined();
    expect(parseWholeNumber("abc")).toBeUndefined();
    expect(parseWholeNumber("+5")).toBeUndefined();
    expect(parseWholeNumber("")).toBeUndefined();
  });

  it("validates low-stock threshold values", () => {
    expect(validateThresholdForm({ low_stock_threshold: "0" })).toEqual({});
    expect(validateThresholdForm({ low_stock_threshold: "1000000000" })).toEqual({});
    expect(hasThresholdFormErrors(validateThresholdForm({ low_stock_threshold: "5" }))).toBe(
      false,
    );

    const negative = validateThresholdForm({ low_stock_threshold: "-1" });
    expect(negative.low_stock_threshold).toBe("Enter a stock threshold from 0 to 1000000000.");
    expect(hasThresholdFormErrors(negative)).toBe(true);
    expect(
      validateThresholdForm({ low_stock_threshold: "1000000001" }).low_stock_threshold,
    ).toBeDefined();
    expect(validateThresholdForm({ low_stock_threshold: "2.5" }).low_stock_threshold).toBeDefined();
  });

  it("validates stock adjustment values", () => {
    expect(
      validateAdjustmentForm({ delta: "25", reason: "Restock" }),
    ).toEqual({});
    expect(validateAdjustmentForm({ delta: "-5", reason: "" })).toEqual({});
    expect(hasAdjustmentFormErrors(validateAdjustmentForm({ delta: "1", reason: "" }))).toBe(
      false,
    );

    const zero = validateAdjustmentForm({ delta: "0", reason: "" });
    expect(zero.delta).toBe("Enter a non-zero whole number between -1000000000 and 1000000000.");
    expect(hasAdjustmentFormErrors(zero)).toBe(true);
    expect(validateAdjustmentForm({ delta: "1000000001", reason: "" }).delta).toBeDefined();
    expect(validateAdjustmentForm({ delta: "1.5", reason: "" }).delta).toBeDefined();
    expect(validateAdjustmentForm({ delta: "5", reason: "x".repeat(256) }).reason).toBe(
      "Reason must be 255 characters or fewer.",
    );
  });

  it("builds API payloads with normalized values", () => {
    expect(buildThresholdInput({ low_stock_threshold: " 12 " })).toEqual({
      low_stock_threshold: 12,
    });
    expect(buildAdjustmentInput({ delta: " 8 ", reason: "  Restock  " })).toEqual({
      delta: 8,
      reason: "Restock",
    });
    expect(buildAdjustmentInput({ delta: "-3", reason: "   " })).toEqual({
      delta: -3,
      reason: null,
    });
    expect(() => buildThresholdInput({ low_stock_threshold: "-2" })).toThrow();
    expect(() => buildAdjustmentInput({ delta: "0", reason: "" })).toThrow();
  });

  it("maps server validation details to form fields", () => {
    expect(
      thresholdFieldErrorsFromDetails([
        { field: "low_stock_threshold", message: "must be between 0 and 1000000000" },
        { field: "other", message: "ignored" },
      ]),
    ).toEqual({ low_stock_threshold: "must be between 0 and 1000000000" });

    expect(
      adjustmentFieldErrorsFromDetails([
        { field: "delta", message: "must not cause quantity_on_hand to exceed 1000000000" },
        { field: "reason", message: "must be at most 255 characters" },
        { field: "other", message: "ignored" },
      ]),
    ).toEqual({
      delta: "must not cause quantity_on_hand to exceed 1000000000",
      reason: "must be at most 255 characters",
    });
  });
});
