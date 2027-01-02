import type { OrderStatus } from "../api/types";

const transitions: Record<OrderStatus, readonly OrderStatus[]> = {
  pending: ["confirmed", "cancelled"],
  confirmed: ["processing", "cancelled"],
  processing: ["shipped", "cancelled"],
  shipped: ["delivered"],
  delivered: [],
  cancelled: [],
};

const actionLabels: Record<OrderStatus, string> = {
  pending: "Set pending",
  confirmed: "Confirm order",
  processing: "Start processing",
  shipped: "Mark as shipped",
  delivered: "Mark as delivered",
  cancelled: "Cancel order",
};

export function allowedOrderTransitions(status: OrderStatus): OrderStatus[] {
  return [...transitions[status]];
}

export function orderStatusActionLabel(status: OrderStatus): string {
  return actionLabels[status];
}

export function isOrderCancellable(status: OrderStatus): boolean {
  return transitions[status].includes("cancelled");
}
