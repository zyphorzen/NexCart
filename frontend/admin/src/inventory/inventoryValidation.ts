import type {
  ApiErrorDetail,
  CreateInventoryAdjustmentInput,
  UpdateInventoryInput,
} from "../api/types";

export const maximumInventoryQuantity = 1_000_000_000;

export interface ThresholdFormValues {
  low_stock_threshold: string;
}

export type ThresholdField = "low_stock_threshold";

export type ThresholdFormErrors = Partial<Record<ThresholdField, string>>;

export interface AdjustmentFormValues {
  delta: string;
  reason: string;
}

export type AdjustmentField = "delta" | "reason";

export type AdjustmentFormErrors = Partial<Record<AdjustmentField, string>>;

export const emptyAdjustmentFormValues: AdjustmentFormValues = {
  delta: "",
  reason: "",
};

const integerPattern = /^-?[0-9]+$/u;
const adjustmentFields: readonly AdjustmentField[] = ["delta", "reason"];

export function parseWholeNumber(value: string): number | undefined {
  const trimmed = value.trim();
  if (!integerPattern.test(trimmed)) {
    return undefined;
  }
  const parsed = Number(trimmed);
  return Number.isSafeInteger(parsed) ? parsed : undefined;
}

export function validateThresholdForm(values: ThresholdFormValues): ThresholdFormErrors {
  const threshold = parseWholeNumber(values.low_stock_threshold);
  if (threshold === undefined || threshold < 0 || threshold > maximumInventoryQuantity) {
    return {
      low_stock_threshold: "Enter a stock threshold from 0 to 1000000000.",
    };
  }
  return {};
}

export function hasThresholdFormErrors(errors: ThresholdFormErrors): boolean {
  return Object.keys(errors).length > 0;
}

export function validateAdjustmentForm(values: AdjustmentFormValues): AdjustmentFormErrors {
  const errors: AdjustmentFormErrors = {};
  const delta = parseWholeNumber(values.delta);
  if (
    delta === undefined ||
    delta === 0 ||
    delta < -maximumInventoryQuantity ||
    delta > maximumInventoryQuantity
  ) {
    errors.delta = "Enter a non-zero whole number between -1000000000 and 1000000000.";
  }
  if (values.reason.trim().length > 255) {
    errors.reason = "Reason must be 255 characters or fewer.";
  }
  return errors;
}

export function hasAdjustmentFormErrors(errors: AdjustmentFormErrors): boolean {
  return Object.keys(errors).length > 0;
}

export function buildThresholdInput(values: ThresholdFormValues): UpdateInventoryInput {
  const threshold = parseWholeNumber(values.low_stock_threshold);
  if (threshold === undefined || threshold < 0 || threshold > maximumInventoryQuantity) {
    throw new Error("The stock threshold is invalid.");
  }
  return { low_stock_threshold: threshold };
}

export function buildAdjustmentInput(values: AdjustmentFormValues): CreateInventoryAdjustmentInput {
  const delta = parseWholeNumber(values.delta);
  if (
    delta === undefined ||
    delta === 0 ||
    delta < -maximumInventoryQuantity ||
    delta > maximumInventoryQuantity
  ) {
    throw new Error("The stock adjustment is invalid.");
  }
  const reason = values.reason.trim();
  return {
    delta,
    reason: reason.length > 0 ? reason : null,
  };
}

export function thresholdFieldErrorsFromDetails(
  details: readonly ApiErrorDetail[],
): ThresholdFormErrors {
  const errors: ThresholdFormErrors = {};
  for (const detail of details) {
    if (detail.field === "low_stock_threshold") {
      errors.low_stock_threshold = detail.message;
    }
  }
  return errors;
}

export function adjustmentFieldErrorsFromDetails(
  details: readonly ApiErrorDetail[],
): AdjustmentFormErrors {
  const errors: AdjustmentFormErrors = {};
  for (const detail of details) {
    const field = adjustmentFields.find((candidate) => candidate === detail.field);
    if (field !== undefined) {
      errors[field] = detail.message;
    }
  }
  return errors;
}
