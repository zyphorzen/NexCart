import type {
  OrderStatus,
  Payment,
  PaymentStatus,
  ShippingAddress,
} from "../api/types";

const orderStatusLabels: Record<OrderStatus, string> = {
  pending: "Pending",
  confirmed: "Confirmed",
  processing: "Processing",
  shipped: "Shipped",
  delivered: "Delivered",
  cancelled: "Cancelled",
};

const paymentStatusLabels: Record<PaymentStatus, string> = {
  pending: "Pending",
  paid: "Paid",
  failed: "Failed",
  cancelled: "Cancelled",
  refunded: "Refunded",
};

export function formatOrderStatus(status: OrderStatus): string {
  return orderStatusLabels[status];
}

export function formatPaymentStatus(status: PaymentStatus): string {
  return paymentStatusLabels[status];
}

export function formatPaymentAmount(payment: Payment): string {
  const amount = Number(payment.amount);
  if (!Number.isFinite(amount)) {
    return `${payment.amount} ${payment.currency}`;
  }
  try {
    return new Intl.NumberFormat("en-US", {
      style: "currency",
      currency: payment.currency,
    }).format(amount);
  } catch {
    return `${payment.amount} ${payment.currency}`;
  }
}

export function formatAddressLines(address: ShippingAddress): string[] {
  const lines = [address.address_line_1];
  if (address.address_line_2 !== null && address.address_line_2.length > 0) {
    lines.push(address.address_line_2);
  }
  const locality = [address.city, address.state, address.postal_code]
    .filter((part): part is string => part !== null && part.length > 0)
    .join(", ");
  lines.push(locality);
  lines.push(address.country_code);
  return lines;
}
