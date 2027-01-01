import { describe, expect, it } from "vitest";

import { buildOrderTracking, orderTrackingStages } from "./orderTracking";

describe("order tracking", () => {
  it("marks the current stage and completes earlier stages", () => {
    const steps = buildOrderTracking("shipped");
    expect(steps.map((step) => step.status)).toEqual(
      orderTrackingStages.map((stage) => stage.status),
    );
    expect(steps.map((step) => step.state)).toEqual([
      "completed",
      "completed",
      "completed",
      "current",
      "upcoming",
    ]);
  });

  it("marks the first stage current for pending orders and all complete for delivered", () => {
    expect(buildOrderTracking("pending").map((step) => step.state)).toEqual([
      "current",
      "upcoming",
      "upcoming",
      "upcoming",
      "upcoming",
    ]);
    expect(buildOrderTracking("delivered").map((step) => step.state)).toEqual([
      "completed",
      "completed",
      "completed",
      "completed",
      "current",
    ]);
  });

  it("returns no tracking stages for cancelled orders", () => {
    expect(buildOrderTracking("cancelled")).toEqual([]);
  });
});
