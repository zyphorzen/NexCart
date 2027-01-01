import { describe, expect, it } from "vitest";

import {
  buildAdminCategoryListQuery,
  categorySortOptionValue,
  hasActiveAdminCategoryFilters,
  parseAdminCategorySearchParams,
  parseCategorySortOption,
} from "./categoryQuery";

describe("admin category query helpers", () => {
  it("parses category search parameters with defaults and valid filters", () => {
    expect(parseAdminCategorySearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
      search: undefined,
      isActive: undefined,
      sortBy: "name",
      sortOrder: "asc",
    });

    const parsed = parseAdminCategorySearchParams(
      new URLSearchParams("page=3&search=%20audio%20&is_active=true&sort_by=updated_at&sort_order=desc"),
    );
    expect(parsed).toEqual({
      page: 3,
      perPage: 10,
      search: "audio",
      isActive: true,
      sortBy: "updated_at",
      sortOrder: "desc",
    });
  });

  it("ignores invalid category search parameters", () => {
    const parsed = parseAdminCategorySearchParams(
      new URLSearchParams("page=abc&is_active=yes&sort_by=slug&sort_order=sideways"),
    );
    expect(parsed.page).toBe(1);
    expect(parsed.isActive).toBeUndefined();
    expect(parsed.sortBy).toBe("name");
    expect(parsed.sortOrder).toBe("asc");
  });

  it("builds API queries and detects active filters", () => {
    const defaults = parseAdminCategorySearchParams(new URLSearchParams());
    expect(buildAdminCategoryListQuery(defaults)).toEqual({
      page: 1,
      per_page: 10,
      sort_by: "name",
      sort_order: "asc",
    });
    expect(hasActiveAdminCategoryFilters(defaults)).toBe(false);

    const filtered = { ...defaults, search: "audio", isActive: false, sortBy: "created_at" as const, sortOrder: "desc" as const };
    expect(buildAdminCategoryListQuery(filtered)).toEqual({
      page: 1,
      per_page: 10,
      search: "audio",
      is_active: false,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(hasActiveAdminCategoryFilters(filtered)).toBe(true);
  });

  it("parses and serializes category sort options", () => {
    expect(categorySortOptionValue("name", "asc")).toBe("name:asc");
    expect(parseCategorySortOption("updated_at:desc")).toEqual({
      sortBy: "updated_at",
      sortOrder: "desc",
    });
    expect(parseCategorySortOption("unknown")).toEqual({ sortBy: "name", sortOrder: "asc" });
  });
});
