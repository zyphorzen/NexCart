import type { OrderStatus } from "../api/types";

export type OrderTrackingStatus = Exclude<OrderStatus, "cancelled">;

export type OrderTrackingStepState = "completed" | "current" | "upcoming";

export interface OrderTrackingStage {
  status: OrderTrackingStatus;
  label: string;
}

export interface OrderTrackingStep extends OrderTrackingStage {
  state: OrderTrackingStepState;
}

export const orderTrackingStages: readonly OrderTrackingStage[] = [
  { status: "pending", label: "Order placed" },
  { status: "confirmed", label: "Confirmed" },
  { status: "processing", label: "Processing" },
  { status: "shipped", label: "Shipped" },
  { status: "delivered", label: "Delivered" },
];

export function buildOrderTracking(status: OrderStatus): OrderTrackingStep[] {
  if (status === "cancelled") {
    return [];
  }
  const currentIndex = orderTrackingStages.findIndex((stage) => stage.status === status);
  return orderTrackingStages.map((stage, index) => ({
    status: stage.status,
    label: stage.label,
    state: index < currentIndex ? "completed" : index === currentIndex ? "current" : "upcoming",
  }));
}
