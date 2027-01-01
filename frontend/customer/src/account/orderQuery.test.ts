import { describe, expect, it } from "vitest";

import {
  buildOrderListQuery,
  formatOrderCount,
  hasActiveOrderFilters,
  parseOrderSearchParams,
  parseOrderStatus,
  parseSortOption,
  sortOptionValue,
} from "./orderQuery";

describe("order list query helpers", () => {
  it("parses defaults and valid search parameters", () => {
    expect(parseOrderSearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
      status: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });

    expect(
      parseOrderSearchParams(
        new URLSearchParams("page=3&status=shipped&sort_by=total_amount&sort_order=asc"),
      ),
    ).toEqual({
      page: 3,
      perPage: 10,
      status: "shipped",
      sortBy: "total_amount",
      sortOrder: "asc",
    });
  });

  it("falls back for invalid pagination, status, and sorting values", () => {
    expect(
      parseOrderSearchParams(
        new URLSearchParams("page=0&status=unknown&sort_by=user_id&sort_order=sideways"),
      ),
    ).toEqual({
      page: 1,
      perPage: 10,
      status: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });
    expect(parseOrderSearchParams(new URLSearchParams("page=1000001")).page).toBe(1);
    expect(parseOrderStatus("delivered")).toBe("delivered");
    expect(parseOrderStatus(null)).toBeUndefined();
  });

  it("builds API queries and detects active filters", () => {
    const defaults = parseOrderSearchParams(new URLSearchParams());
    expect(buildOrderListQuery(defaults)).toEqual({
      page: 1,
      per_page: 10,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(hasActiveOrderFilters(defaults)).toBe(false);

    const filtered = parseOrderSearchParams(
      new URLSearchParams("status=pending&sort_by=total_amount&sort_order=asc"),
    );
    expect(buildOrderListQuery(filtered)).toEqual({
      page: 1,
      per_page: 10,
      status: "pending",
      sort_by: "total_amount",
      sort_order: "asc",
    });
    expect(hasActiveOrderFilters(filtered)).toBe(true);
  });

  it("maps sort options and formats order counts", () => {
    expect(sortOptionValue("total_amount", "asc")).toBe("total_amount:asc");
    expect(parseSortOption("total_amount:asc")).toEqual({
      sortBy: "total_amount",
      sortOrder: "asc",
    });
    expect(parseSortOption("unknown")).toEqual({
      sortBy: "created_at",
      sortOrder: "desc",
    });
    expect(formatOrderCount(1)).toBe("1 order");
    expect(formatOrderCount(4)).toBe("4 orders");
  });
});
