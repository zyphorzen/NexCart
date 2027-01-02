import { describe, expect, it } from "vitest";

import type { Payment, ShippingAddress } from "../api/types";
import {
  formatAddressLines,
  formatOrderStatus,
  formatPaymentAmount,
  formatPaymentStatus,
} from "./format";

const address: ShippingAddress = {
  recipient_name: "Budi Buyer",
  phone: "+628123456789",
  address_line_1: "Jl. Sudirman No. 10",
  address_line_2: "Unit 5",
  city: "Jakarta",
  state: "DKI Jakarta",
  postal_code: "10220",
  country_code: "ID",
};

const payment: Payment = {
  id: 44,
  order_id: 101,
  user_id: 7,
  provider: "mock",
  provider_reference: "mock_pay-101",
  idempotency_key: "pay-101",
  status: "pending",
  amount: "259.98",
  currency: "USD",
  failure_reason: null,
  paid_at: null,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
};

describe("admin order formatting", () => {
  it("formats order and payment statuses", () => {
    expect(formatOrderStatus("pending")).toBe("Pending");
    expect(formatOrderStatus("cancelled")).toBe("Cancelled");
    expect(formatPaymentStatus("paid")).toBe("Paid");
    expect(formatPaymentStatus("refunded")).toBe("Refunded");
  });

  it("formats payment amounts using the payment currency", () => {
    expect(formatPaymentAmount(payment)).toBe("$259.98");
    expect(formatPaymentAmount({ ...payment, amount: "invalid" })).toBe("invalid USD");
  });

  it("formats shipping address lines with optional values", () => {
    expect(formatAddressLines(address)).toEqual([
      "Jl. Sudirman No. 10",
      "Unit 5",
      "Jakarta, DKI Jakarta, 10220",
      "ID",
    ]);
    expect(
      formatAddressLines({
        ...address,
        address_line_2: null,
        state: null,
      }),
    ).toEqual(["Jl. Sudirman No. 10", "Jakarta, 10220", "ID"]);
  });
});
