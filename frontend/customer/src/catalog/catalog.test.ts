import { describe, expect, it } from "vitest";

import { formatPrice, formatProductCount } from "./format";
import {
  buildProductListQuery,
  hasActiveProductFilters,
  isValidPriceAmount,
  parsePositiveInteger,
  parseProductSearchParams,
  parseSortOption,
  priceToCents,
  sortOptionValue,
} from "./productQuery";

describe("catalog formatting", () => {
  it("formats prices and product counts for display", () => {
    expect(formatPrice("129.99")).toBe("$129.99");
    expect(formatPrice("1234.5")).toBe("$1,234.50");
    expect(formatPrice("not-a-number")).toBe("$not-a-number");
    expect(formatProductCount(0)).toBe("0 products");
    expect(formatProductCount(1)).toBe("1 product");
    expect(formatProductCount(4)).toBe("4 products");
  });
});

describe("product query parsing", () => {
  it("parses supported search parameters and applies defaults", () => {
    const parsed = parseProductSearchParams(
      new URLSearchParams(
        "page=2&search=+lamp+&category_id=3&min_price=10&max_price=50.5&sort_by=price&sort_order=asc",
      ),
    );
    expect(parsed).toEqual({
      page: 2,
      perPage: 12,
      search: "lamp",
      categoryId: 3,
      minPrice: "10",
      maxPrice: "50.5",
      sortBy: "price",
      sortOrder: "asc",
    });

    expect(
      parseProductSearchParams(
        new URLSearchParams(
          "page=9999999&search=%20%20&category_id=abc&min_price=-1&max_price=1.234&sort_by=unknown&sort_order=sideways",
        ),
      ),
    ).toEqual({
      page: 1,
      perPage: 12,
      search: undefined,
      categoryId: undefined,
      minPrice: undefined,
      maxPrice: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });
  });

  it("validates amounts, ids, sort options, and query construction", () => {
    expect(isValidPriceAmount("0")).toBe(true);
    expect(isValidPriceAmount(" 19.5 ")).toBe(true);
    expect(isValidPriceAmount("9999999999.99")).toBe(true);
    expect(isValidPriceAmount("-1")).toBe(false);
    expect(isValidPriceAmount("1.234")).toBe(false);
    expect(isValidPriceAmount("10000000000")).toBe(false);
    expect(parsePositiveInteger("42")).toBe(42);
    expect(parsePositiveInteger("0")).toBeUndefined();
    expect(parsePositiveInteger("abc")).toBeUndefined();
    expect(priceToCents("12.5")).toBe(1250);
    expect(priceToCents("9.99")).toBe(999);

    expect(sortOptionValue("price", "desc")).toBe("price:desc");
    expect(parseSortOption("price:desc")).toEqual({ sortBy: "price", sortOrder: "desc" });
    expect(parseSortOption("unknown")).toEqual({ sortBy: "created_at", sortOrder: "desc" });

    const defaults = {
      page: 1,
      perPage: 12,
      search: undefined,
      categoryId: undefined,
      minPrice: undefined,
      maxPrice: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    } as const;
    expect(buildProductListQuery(defaults)).toEqual({
      page: 1,
      per_page: 12,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(hasActiveProductFilters(defaults)).toBe(false);
    expect(
      hasActiveProductFilters({
        ...defaults,
        search: "lamp",
        categoryId: 2,
        minPrice: "10",
        maxPrice: "50",
      }),
    ).toBe(true);
    expect(
      buildProductListQuery({
        ...defaults,
        search: "lamp",
        categoryId: 2,
        minPrice: "10",
        maxPrice: "50",
        sortBy: "price",
        sortOrder: "asc",
      }),
    ).toEqual({
      page: 1,
      per_page: 12,
      search: "lamp",
      category_id: 2,
      min_price: "10",
      max_price: "50",
      sort_by: "price",
      sort_order: "asc",
    });
  });
});
