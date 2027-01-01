import { describe, expect, it } from "vitest";

import {
  buildAdminInventoryListQuery,
  buildInventoryAdjustmentListQuery,
  hasActiveAdminInventoryFilters,
  inventorySortOptionValue,
  parseAdminInventorySearchParams,
  parseInventoryAdjustmentSearchParams,
  parseInventorySortOption,
} from "./inventoryQuery";

describe("admin inventory query helpers", () => {
  it("parses inventory search parameters with defaults and valid filters", () => {
    expect(parseAdminInventorySearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
      productId: undefined,
      lowStock: undefined,
      sortBy: "updated_at",
      sortOrder: "desc",
    });

    const parsed = parseAdminInventorySearchParams(
      new URLSearchParams(
        "page=3&product_id=7&low_stock=true&sort_by=quantity_available&sort_order=asc",
      ),
    );
    expect(parsed).toEqual({
      page: 3,
      perPage: 10,
      productId: 7,
      lowStock: true,
      sortBy: "quantity_available",
      sortOrder: "asc",
    });
  });

  it("ignores invalid inventory search parameters", () => {
    const parsed = parseAdminInventorySearchParams(
      new URLSearchParams(
        "page=0&product_id=abc&low_stock=maybe&sort_by=quantity_reserved&sort_order=up",
      ),
    );
    expect(parsed.page).toBe(1);
    expect(parsed.productId).toBeUndefined();
    expect(parsed.lowStock).toBeUndefined();
    expect(parsed.sortBy).toBe("updated_at");
    expect(parsed.sortOrder).toBe("desc");

    const highPage = parseAdminInventorySearchParams(
      new URLSearchParams("page=1000001&product_id=0&low_stock=false"),
    );
    expect(highPage.page).toBe(1);
    expect(highPage.productId).toBeUndefined();
    expect(highPage.lowStock).toBe(false);
  });

  it("builds API queries and detects active filters", () => {
    const defaults = parseAdminInventorySearchParams(new URLSearchParams());
    expect(buildAdminInventoryListQuery(defaults)).toEqual({
      page: 1,
      per_page: 10,
      sort_by: "updated_at",
      sort_order: "desc",
    });
    expect(hasActiveAdminInventoryFilters(defaults)).toBe(false);

    const filtered = {
      ...defaults,
      productId: 7,
      lowStock: true,
      sortBy: "quantity_on_hand" as const,
      sortOrder: "asc" as const,
    };
    expect(buildAdminInventoryListQuery(filtered)).toEqual({
      page: 1,
      per_page: 10,
      product_id: 7,
      low_stock: true,
      sort_by: "quantity_on_hand",
      sort_order: "asc",
    });
    expect(hasActiveAdminInventoryFilters(filtered)).toBe(true);
  });

  it("parses and serializes inventory sort options", () => {
    expect(inventorySortOptionValue("quantity_available", "asc")).toBe(
      "quantity_available:asc",
    );
    expect(parseInventorySortOption("product_id:desc")).toEqual({
      sortBy: "product_id",
      sortOrder: "desc",
    });
    expect(parseInventorySortOption("unknown")).toEqual({
      sortBy: "updated_at",
      sortOrder: "desc",
    });
  });

  it("parses and builds adjustment pagination queries", () => {
    expect(parseInventoryAdjustmentSearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
    });
    const parsed = parseInventoryAdjustmentSearchParams(new URLSearchParams("page=4"));
    expect(parsed).toEqual({ page: 4, perPage: 10 });
    expect(buildInventoryAdjustmentListQuery(parsed)).toEqual({ page: 4, per_page: 10 });
  });
});
