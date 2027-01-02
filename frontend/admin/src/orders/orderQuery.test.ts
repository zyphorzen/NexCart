import { describe, expect, it } from "vitest";

import {
  buildAdminOrderListQuery,
  buildOrderPaymentListQuery,
  hasActiveAdminOrderFilters,
  orderSortOptionValue,
  parseAdminOrderSearchParams,
  parseAdminOrderSortOption,
  parseOrderPaymentSearchParams,
  parseOrderStatus,
} from "./orderQuery";

describe("admin order query helpers", () => {
  it("parses order search parameters with defaults and valid filters", () => {
    expect(parseAdminOrderSearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
      status: undefined,
      userId: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });

    const parsed = parseAdminOrderSearchParams(
      new URLSearchParams(
        "page=3&status=processing&user_id=7&sort_by=total_amount&sort_order=asc",
      ),
    );
    expect(parsed).toEqual({
      page: 3,
      perPage: 10,
      status: "processing",
      userId: 7,
      sortBy: "total_amount",
      sortOrder: "asc",
    });
  });

  it("ignores invalid order search parameters", () => {
    const parsed = parseAdminOrderSearchParams(
      new URLSearchParams(
        "page=0&status=refunded&user_id=abc&sort_by=status&sort_order=up",
      ),
    );
    expect(parsed).toEqual({
      page: 1,
      perPage: 10,
      status: undefined,
      userId: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });

    const highPage = parseAdminOrderSearchParams(
      new URLSearchParams("page=1000001&user_id=0&status=shipped"),
    );
    expect(highPage.page).toBe(1);
    expect(highPage.userId).toBeUndefined();
    expect(highPage.status).toBe("shipped");
  });

  it("builds API queries and detects active filters", () => {
    const defaults = parseAdminOrderSearchParams(new URLSearchParams());
    expect(buildAdminOrderListQuery(defaults)).toEqual({
      page: 1,
      per_page: 10,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(hasActiveAdminOrderFilters(defaults)).toBe(false);

    const filtered = {
      ...defaults,
      status: "pending" as const,
      userId: 7,
      sortBy: "updated_at" as const,
      sortOrder: "asc" as const,
    };
    expect(buildAdminOrderListQuery(filtered)).toEqual({
      page: 1,
      per_page: 10,
      status: "pending",
      user_id: 7,
      sort_by: "updated_at",
      sort_order: "asc",
    });
    expect(hasActiveAdminOrderFilters(filtered)).toBe(true);
  });

  it("parses and serializes order sort options", () => {
    expect(orderSortOptionValue("total_amount", "desc")).toBe("total_amount:desc");
    expect(parseAdminOrderSortOption("updated_at:asc")).toEqual({
      sortBy: "updated_at",
      sortOrder: "asc",
    });
    expect(parseAdminOrderSortOption("unknown")).toEqual({
      sortBy: "created_at",
      sortOrder: "desc",
    });
  });

  it("parses known order statuses and ignores unknown values", () => {
    expect(parseOrderStatus("delivered")).toBe("delivered");
    expect(parseOrderStatus("cancelled")).toBe("cancelled");
    expect(parseOrderStatus("")).toBeUndefined();
    expect(parseOrderStatus("unknown")).toBeUndefined();
  });

  it("parses and builds order payment pagination queries", () => {
    expect(parseOrderPaymentSearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
    });
    const parsed = parseOrderPaymentSearchParams(new URLSearchParams("page=4"));
    expect(parsed).toEqual({ page: 4, perPage: 10 });
    expect(buildOrderPaymentListQuery(101, parsed)).toEqual({
      page: 4,
      per_page: 10,
      order_id: 101,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(parseOrderPaymentSearchParams(new URLSearchParams("page=invalid")).page).toBe(1);
  });
});
