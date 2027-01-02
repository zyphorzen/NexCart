import { describe, expect, it } from "vitest";

import {
  buildAdminCustomerListQuery,
  customerSortOptionValue,
  hasActiveAdminCustomerFilters,
  parseAccountStatus,
  parseAdminCustomerSearchParams,
  parseAdminCustomerSortOption,
  parseUserRole,
} from "./customerQuery";

describe("admin customer query helpers", () => {
  it("parses customer search parameters with defaults and valid filters", () => {
    expect(parseAdminCustomerSearchParams(new URLSearchParams())).toEqual({
      page: 1,
      perPage: 10,
      search: undefined,
      role: undefined,
      isActive: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });

    const parsed = parseAdminCustomerSearchParams(
      new URLSearchParams(
        "page=3&search=budi&role=admin&is_active=false&sort_by=full_name&sort_order=asc",
      ),
    );
    expect(parsed).toEqual({
      page: 3,
      perPage: 10,
      search: "budi",
      role: "admin",
      isActive: false,
      sortBy: "full_name",
      sortOrder: "asc",
    });
  });

  it("trims search and ignores invalid customer search parameters", () => {
    const parsed = parseAdminCustomerSearchParams(
      new URLSearchParams(
        "page=0&search=%20%20sari%20%20&role=owner&is_active=yes&sort_by=role&sort_order=up",
      ),
    );
    expect(parsed).toEqual({
      page: 1,
      perPage: 10,
      search: "sari",
      role: undefined,
      isActive: undefined,
      sortBy: "created_at",
      sortOrder: "desc",
    });

    const highPage = parseAdminCustomerSearchParams(
      new URLSearchParams("page=1000001&search=%20%20%20&role=customer&is_active=true"),
    );
    expect(highPage.page).toBe(1);
    expect(highPage.search).toBeUndefined();
    expect(highPage.role).toBe("customer");
    expect(highPage.isActive).toBe(true);

    const longSearch = parseAdminCustomerSearchParams(
      new URLSearchParams(`search=${"a".repeat(120)}`),
    );
    expect(longSearch.search).toHaveLength(100);
  });

  it("builds API queries and detects active filters", () => {
    const defaults = parseAdminCustomerSearchParams(new URLSearchParams());
    expect(buildAdminCustomerListQuery(defaults)).toEqual({
      page: 1,
      per_page: 10,
      sort_by: "created_at",
      sort_order: "desc",
    });
    expect(hasActiveAdminCustomerFilters(defaults)).toBe(false);

    const filtered = {
      ...defaults,
      search: "budi",
      role: "customer" as const,
      isActive: true,
      sortBy: "email" as const,
      sortOrder: "asc" as const,
    };
    expect(buildAdminCustomerListQuery(filtered)).toEqual({
      page: 1,
      per_page: 10,
      search: "budi",
      role: "customer",
      is_active: true,
      sort_by: "email",
      sort_order: "asc",
    });
    expect(hasActiveAdminCustomerFilters(filtered)).toBe(true);
  });

  it("parses and serializes customer sort options", () => {
    expect(customerSortOptionValue("full_name", "asc")).toBe("full_name:asc");
    expect(parseAdminCustomerSortOption("updated_at:desc")).toEqual({
      sortBy: "updated_at",
      sortOrder: "desc",
    });
    expect(parseAdminCustomerSortOption("unknown")).toEqual({
      sortBy: "created_at",
      sortOrder: "desc",
    });
  });

  it("parses user roles and account statuses", () => {
    expect(parseUserRole("customer")).toBe("customer");
    expect(parseUserRole("admin")).toBe("admin");
    expect(parseUserRole("")).toBeUndefined();
    expect(parseUserRole("owner")).toBeUndefined();
    expect(parseAccountStatus("true")).toBe(true);
    expect(parseAccountStatus("false")).toBe(false);
    expect(parseAccountStatus("")).toBeUndefined();
    expect(parseAccountStatus("1")).toBeUndefined();
  });
});
