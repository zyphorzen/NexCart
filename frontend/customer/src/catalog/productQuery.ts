import type { ProductListQuery, ProductSortField, SortOrder } from "../api/types";

export const PRODUCTS_PER_PAGE = 12;
export const MAXIMUM_PRODUCT_PAGE = 1_000_000;

export interface ProductListParams {
  page: number;
  perPage: number;
  search: string | undefined;
  categoryId: number | undefined;
  minPrice: string | undefined;
  maxPrice: string | undefined;
  sortBy: ProductSortField;
  sortOrder: SortOrder;
}

export interface ProductSortOption {
  value: string;
  label: string;
  sortBy: ProductSortField;
  sortOrder: SortOrder;
}

export const productSortOptions: readonly ProductSortOption[] = [
  { value: "created_at:desc", label: "Newest", sortBy: "created_at", sortOrder: "desc" },
  { value: "name:asc", label: "Name: A to Z", sortBy: "name", sortOrder: "asc" },
  { value: "name:desc", label: "Name: Z to A", sortBy: "name", sortOrder: "desc" },
  { value: "price:asc", label: "Price: low to high", sortBy: "price", sortOrder: "asc" },
  { value: "price:desc", label: "Price: high to low", sortBy: "price", sortOrder: "desc" },
];

const positiveIntegerPattern = /^[1-9][0-9]*$/u;
const priceAmountPattern = /^[0-9]{1,10}(?:\.[0-9]{1,2})?$/u;
const productSortFields: readonly ProductSortField[] = ["name", "price", "created_at", "updated_at"];

export function parsePositiveInteger(value: string | null): number | undefined {
  if (value === null) {
    return undefined;
  }
  const trimmed = value.trim();
  if (!positiveIntegerPattern.test(trimmed)) {
    return undefined;
  }
  const parsed = Number(trimmed);
  return Number.isSafeInteger(parsed) ? parsed : undefined;
}

export function isValidPriceAmount(value: string): boolean {
  return priceAmountPattern.test(value.trim());
}

function parsePage(value: string | null): number {
  const parsed = parsePositiveInteger(value);
  if (parsed === undefined || parsed > MAXIMUM_PRODUCT_PAGE) {
    return 1;
  }
  return parsed;
}

function parsePrice(value: string | null): string | undefined {
  if (value === null) {
    return undefined;
  }
  const trimmed = value.trim();
  return isValidPriceAmount(trimmed) ? trimmed : undefined;
}

function parseSearch(value: string | null): string | undefined {
  if (value === null) {
    return undefined;
  }
  const trimmed = value.trim().slice(0, 100);
  return trimmed.length > 0 ? trimmed : undefined;
}

function parseSortField(value: string | null): ProductSortField {
  if (value !== null && productSortFields.includes(value as ProductSortField)) {
    return value as ProductSortField;
  }
  return "created_at";
}

function parseSortOrder(value: string | null): SortOrder {
  return value === "asc" ? "asc" : "desc";
}

export function sortOptionValue(sortBy: ProductSortField, sortOrder: SortOrder): string {
  return `${sortBy}:${sortOrder}`;
}

export function parseSortOption(value: string): { sortBy: ProductSortField; sortOrder: SortOrder } {
  const option = productSortOptions.find((candidate) => candidate.value === value);
  if (option === undefined) {
    return { sortBy: "created_at", sortOrder: "desc" };
  }
  return { sortBy: option.sortBy, sortOrder: option.sortOrder };
}

export function parseProductSearchParams(searchParams: URLSearchParams): ProductListParams {
  return {
    page: parsePage(searchParams.get("page")),
    perPage: PRODUCTS_PER_PAGE,
    search: parseSearch(searchParams.get("search")),
    categoryId: parsePositiveInteger(searchParams.get("category_id")),
    minPrice: parsePrice(searchParams.get("min_price")),
    maxPrice: parsePrice(searchParams.get("max_price")),
    sortBy: parseSortField(searchParams.get("sort_by")),
    sortOrder: parseSortOrder(searchParams.get("sort_order")),
  };
}

export function buildProductListQuery(params: ProductListParams): ProductListQuery {
  const query: ProductListQuery = {
    page: params.page,
    per_page: params.perPage,
    sort_by: params.sortBy,
    sort_order: params.sortOrder,
  };
  if (params.search !== undefined) {
    query.search = params.search;
  }
  if (params.categoryId !== undefined) {
    query.category_id = params.categoryId;
  }
  if (params.minPrice !== undefined) {
    query.min_price = params.minPrice;
  }
  if (params.maxPrice !== undefined) {
    query.max_price = params.maxPrice;
  }
  return query;
}

export function hasActiveProductFilters(params: ProductListParams): boolean {
  return (
    params.search !== undefined ||
    params.categoryId !== undefined ||
    params.minPrice !== undefined ||
    params.maxPrice !== undefined ||
    params.sortBy !== "created_at" ||
    params.sortOrder !== "desc"
  );
}

export function priceToCents(value: string): number {
  const [whole = "0", fraction = ""] = value.trim().split(".");
  return Number(whole) * 100 + Number(fraction.padEnd(2, "0"));
}
