import { describe, expect, it } from "vitest";

import {
  buildAdminProductListQuery,
  hasActiveAdminProductFilters,
  isValidPriceAmount,
  parseAdminProductSearchParams,
  parsePositiveInteger,
  parseSortOption,
  priceToCents,
  sortOptionValue,
} from "./productQuery";

describe("admin product query helpers", () => {
  it("parses product search parameters with defaults and valid filters", () => {
    expect(parseAdminProductSearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
      search: undefined,
      categoryId: undefined,
      isActive: undefined,
      minPrice: undefined,
      maxPrice: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });

    const parsed = parseAdminProductSearchParams(
      new URLSearchParams(
        "page=2&search=%20lamp%20&category_id=3&is_active=false&min_price=10&max_price=50.5&sort_by=price&sort_order=asc",
      ),
    );
    expect(parsed).toEqual({
      page: 2,
      perPage: 10,
      search: "lamp",
      categoryId: 3,
      isActive: false,
      minPrice: "10",
      maxPrice: "50.5",
      sortBy: "price",
      sortOrder: "asc",
    });
  });

  it("ignores invalid search parameters", () => {
    const parsed = parseAdminProductSearchParams(
      new URLSearchParams(
        "page=0&category_id=abc&is_active=maybe&min_price=-1&max_price=10000000000&sort_by=sku&sort_order=up",
      ),
    );
    expect(parsed.page).toBe(1);
    expect(parsed.categoryId).toBeUndefined();
    expect(parsed.isActive).toBeUndefined();
    expect(parsed.minPrice).toBeUndefined();
    expect(parsed.maxPrice).toBeUndefined();
    expect(parsed.sortBy).toBe("created_at");
    expect(parsed.sortOrder).toBe("desc");
  });

  it("builds API queries and detects active filters", () => {
    const defaults = parseAdminProductSearchParams(new URLSearchParams());
    expect(buildAdminProductListQuery(defaults)).toEqual({
      page: 1,
      per_page: 10,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(hasActiveAdminProductFilters(defaults)).toBe(false);

    const filtered = {
      ...defaults,
      search: "lamp",
      categoryId: 3,
      isActive: true,
      minPrice: "10",
      maxPrice: "50",
      sortBy: "price" as const,
      sortOrder: "asc" as const,
    };
    expect(buildAdminProductListQuery(filtered)).toEqual({
      page: 1,
      per_page: 10,
      search: "lamp",
      category_id: 3,
      is_active: true,
      min_price: "10",
      max_price: "50",
      sort_by: "price",
      sort_order: "asc",
    });
    expect(hasActiveAdminProductFilters(filtered)).toBe(true);
  });

  it("parses and serializes sort options", () => {
    expect(sortOptionValue("price", "asc")).toBe("price:asc");
    expect(parseSortOption("name:desc")).toEqual({ sortBy: "name", sortOrder: "desc" });
    expect(parseSortOption("unknown")).toEqual({ sortBy: "created_at", sortOrder: "desc" });
  });

  it("validates price amounts and converts them to cents", () => {
    expect(isValidPriceAmount("0")).toBe(true);
    expect(isValidPriceAmount("12.5")).toBe(true);
    expect(isValidPriceAmount("9999999999.99")).toBe(true);
    expect(isValidPriceAmount("00000000001")).toBe(true);
    expect(isValidPriceAmount("10000000000")).toBe(false);
    expect(isValidPriceAmount("1.234")).toBe(false);
    expect(isValidPriceAmount("-1")).toBe(false);
    expect(isValidPriceAmount("")).toBe(false);
    expect(priceToCents("129.99")).toBe(12999);
    expect(priceToCents("45")).toBe(4500);
    expect(parsePositiveInteger(" 12 ")).toBe(12);
    expect(parsePositiveInteger("0")).toBeUndefined();
    expect(parsePositiveInteger(null)).toBeUndefined();
  });
});
