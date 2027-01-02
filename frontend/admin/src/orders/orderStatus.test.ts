import { describe, expect, it } from "vitest";

import {
  allowedOrderTransitions,
  isOrderCancellable,
  orderStatusActionLabel,
} from "./orderStatus";

describe("admin order status rules", () => {
  it("allows only the backend-supported order transitions", () => {
    expect(allowedOrderTransitions("pending")).toEqual(["confirmed", "cancelled"]);
    expect(allowedOrderTransitions("confirmed")).toEqual(["processing", "cancelled"]);
    expect(allowedOrderTransitions("processing")).toEqual(["shipped", "cancelled"]);
    expect(allowedOrderTransitions("shipped")).toEqual(["delivered"]);
    expect(allowedOrderTransitions("delivered")).toEqual([]);
    expect(allowedOrderTransitions("cancelled")).toEqual([]);
  });

  it("marks orders cancellable only before shipment", () => {
    expect(isOrderCancellable("pending")).toBe(true);
    expect(isOrderCancellable("confirmed")).toBe(true);
    expect(isOrderCancellable("processing")).toBe(true);
    expect(isOrderCancellable("shipped")).toBe(false);
    expect(isOrderCancellable("delivered")).toBe(false);
    expect(isOrderCancellable("cancelled")).toBe(false);
  });

  it("labels status actions for fulfillment controls", () => {
    expect(orderStatusActionLabel("confirmed")).toBe("Confirm order");
    expect(orderStatusActionLabel("processing")).toBe("Start processing");
    expect(orderStatusActionLabel("shipped")).toBe("Mark as shipped");
    expect(orderStatusActionLabel("delivered")).toBe("Mark as delivered");
    expect(orderStatusActionLabel("cancelled")).toBe("Cancel order");
  });
});
