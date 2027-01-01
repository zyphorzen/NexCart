import { describe, expect, it } from "vitest";

import type { AdminAccess } from "../api/types";
import { formatPermissionLabel, hasPermission } from "./permissions";

const access: AdminAccess = {
  role: "admin",
  permissions: ["access_admin_area", "manage_orders"],
};

describe("admin permissions", () => {
  it("formats known permissions and preserves unknown names", () => {
    expect(formatPermissionLabel("manage_orders")).toBe("Manage orders");
    expect(formatPermissionLabel("custom_permission")).toBe("custom_permission");
  });

  it("checks permissions against granted admin access", () => {
    expect(hasPermission(access, "manage_orders")).toBe(true);
    expect(hasPermission(access, "manage_products")).toBe(false);
    expect(hasPermission(null, "manage_orders")).toBe(false);
  });
});
