import { useState, type FormEvent } from "react";
import { useSearchParams } from "react-router-dom";

import {
  createAdminCategory,
  deleteAdminCategory,
  updateAdminCategory,
} from "../api/categories";
import { ApiError } from "../api/errors";
import type { Category, CategorySortField, SortOrder } from "../api/types";
import {
  adminCategorySortOptions,
  categorySortOptionValue,
  hasActiveAdminCategoryFilters,
  parseAdminCategorySearchParams,
  parseCategorySortOption,
} from "../catalog/categoryQuery";
import {
  buildCategoryInput,
  categoryToFormValues,
  type CategoryFormValues,
} from "../catalog/categoryValidation";
import { formatRecordCount, formatTimestamp } from "../catalog/format";
import { CatalogTabs } from "../components/catalog/CatalogTabs";
import { CategoryForm } from "../components/catalog/CategoryForm";
import { StatusBadge } from "../components/catalog/StatusBadge";
import { useAdminCategoryList } from "../hooks/useAdminCategories";
import { useAllAdminCategories } from "../hooks/useAllAdminCategories";

interface CategoryFilterValues {
  search: string;
  isActive: boolean | undefined;
}

interface CategoryFilterFormProps {
  initialSearch: string;
  initialIsActive: boolean | undefined;
  hasActiveFilters: boolean;
  onApplyFilters: (values: CategoryFilterValues) => void;
  onClearAll: () => void;
}

function CategoryFilterForm({
  initialSearch,
  initialIsActive,
  hasActiveFilters,
  onApplyFilters,
  onClearAll,
}: CategoryFilterFormProps) {
  const [searchValue, setSearchValue] = useState(initialSearch);
  const [activeValue, setActiveValue] = useState(
    initialIsActive === undefined ? "" : initialIsActive ? "true" : "false",
  );

  const handleSubmit = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    onApplyFilters({
      search: searchValue.trim(),
      isActive: activeValue === "" ? undefined : activeValue === "true",
    });
  };

  return (
    <form
      aria-label="Category filters"
      onSubmit={handleSubmit}
      className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
    >
      <div>
        <h2 className="text-base font-semibold text-slate-900">Filters</h2>
        <p className="mt-1 text-sm text-slate-500">Search categories by name or slug and filter by status.</p>
      </div>

      <div className="grid gap-4 md:grid-cols-3">
        <div className="space-y-1.5">
          <label htmlFor="admin-category-search" className="block text-sm font-medium text-slate-800">
            Search categories
          </label>
          <input
            id="admin-category-search"
            type="search"
            value={searchValue}
            onChange={(event) => {
              setSearchValue(event.target.value);
            }}
            maxLength={100}
            placeholder="Name or slug"
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          />
        </div>

        <div className="space-y-1.5">
          <label htmlFor="admin-category-status" className="block text-sm font-medium text-slate-800">
            Status
          </label>
          <select
            id="admin-category-status"
            value={activeValue}
            onChange={(event) => {
              setActiveValue(event.target.value);
            }}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          >
            <option value="">All statuses</option>
            <option value="true">Active</option>
            <option value="false">Inactive</option>
          </select>
        </div>

        <div className="flex flex-wrap items-end gap-3">
          <button
            type="submit"
            className="inline-flex items-center justify-center rounded-xl bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Apply filters
          </button>
          <button
            type="button"
            onClick={onClearAll}
            disabled={!hasActiveFilters}
            className="inline-flex items-center justify-center rounded-xl border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
          >
            Clear filters
          </button>
        </div>
      </div>
    </form>
  );
}

interface CategorySortSelectProps {
  sortBy: CategorySortField;
  sortOrder: SortOrder;
  onChange: (sortBy: CategorySortField, sortOrder: SortOrder) => void;
}

function CategorySortSelect({ sortBy, sortOrder, onChange }: CategorySortSelectProps) {
  return (
    <div className="flex items-center gap-2">
      <label htmlFor="admin-category-sort" className="text-sm font-medium text-slate-700">
        Sort by
      </label>
      <select
        id="admin-category-sort"
        value={categorySortOptionValue(sortBy, sortOrder)}
        onChange={(event) => {
          const parsed = parseCategorySortOption(event.target.value);
          onChange(parsed.sortBy, parsed.sortOrder);
        }}
        className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
      >
        {adminCategorySortOptions.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function CategoriesPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const query = parseAdminCategorySearchParams(searchParams);
  const { state: categoriesState, reload: reloadCategories } = useAdminCategoryList(query);
  const {
    state: allCategoriesState,
    retry: retryAllCategories,
  } = useAllAdminCategories();
  const [showCreateForm, setShowCreateForm] = useState(false);
  const [editingCategory, setEditingCategory] = useState<Category | null>(null);
  const [notice, setNotice] = useState<string | null>(null);
  const [actionError, setActionError] = useState<string | null>(null);
  const [confirmingId, setConfirmingId] = useState<number | null>(null);
  const [deletingId, setDeletingId] = useState<number | null>(null);

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleApplyFilters = (values: CategoryFilterValues): void => {
    updateSearchParams((params) => {
      if (values.search.length > 0) {
        params.set("search", values.search);
      } else {
        params.delete("search");
      }
      if (values.isActive === undefined) {
        params.delete("is_active");
      } else {
        params.set("is_active", String(values.isActive));
      }
    });
  };

  const handleSortChange = (sortBy: CategorySortField, sortOrder: SortOrder): void => {
    updateSearchParams((params) => {
      if (sortBy === "name" && sortOrder === "asc") {
        params.delete("sort_by");
        params.delete("sort_order");
      } else {
        params.set("sort_by", sortBy);
        params.set("sort_order", sortOrder);
      }
    });
  };

  const handleClearAll = (): void => {
    setSearchParams(new URLSearchParams(), { replace: true });
  };

  const handlePageChange = (nextPage: number): void => {
    const next = new URLSearchParams(searchParams);
    if (nextPage <= 1) {
      next.delete("page");
    } else {
      next.set("page", String(nextPage));
    }
    setSearchParams(next, { replace: true });
  };

  const closeForm = (): void => {
    setShowCreateForm(false);
    setEditingCategory(null);
  };

  const handleCreate = async (values: CategoryFormValues): Promise<void> => {
    await createAdminCategory(buildCategoryInput(values));
    closeForm();
    setNotice("Category created.");
    reloadCategories();
    retryAllCategories();
  };

  const handleUpdate = async (categoryId: number, values: CategoryFormValues): Promise<void> => {
    await updateAdminCategory(categoryId, buildCategoryInput(values));
    closeForm();
    setNotice("Category updated.");
    reloadCategories();
    retryAllCategories();
  };

  const handleDelete = async (categoryId: number): Promise<void> => {
    setActionError(null);
    setDeletingId(categoryId);
    try {
      await deleteAdminCategory(categoryId);
      if (editingCategory?.id === categoryId) {
        closeForm();
      }
      setConfirmingId(null);
      setNotice("Category deleted.");
      reloadCategories();
      retryAllCategories();
    } catch (caught: unknown) {
      setActionError(
        caught instanceof ApiError
          ? caught.message
          : "Unable to delete this category. Please try again.",
      );
    } finally {
      setDeletingId(null);
    }
  };

  const parentNames = new Map<number, string>();
  if (allCategoriesState.status === "success") {
    for (const category of allCategoriesState.categories) {
      parentNames.set(category.id, category.name);
    }
  }

  const formOpen = showCreateForm || editingCategory !== null;
  const hasActiveFilters = hasActiveAdminCategoryFilters(query);
  const filterKey = `${query.search ?? ""}|${query.isActive === undefined ? "" : String(query.isActive)}`;
  const totalItems =
    categoriesState.status === "success"
      ? (categoriesState.pagination?.total_items ?? categoriesState.categories.length)
      : 0;
  const totalPages =
    categoriesState.status === "success" ? (categoriesState.pagination?.total_pages ?? 0) : 0;

  return (
    <section className="space-y-6">
      <header className="flex flex-wrap items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Catalog</p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">
            Product categories
          </h1>
          <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
            Create, organize, and maintain the catalog category hierarchy used by products.
          </p>
        </div>
        {!formOpen && (
          <button
            type="button"
            onClick={() => {
              setActionError(null);
              setNotice(null);
              setEditingCategory(null);
              setShowCreateForm(true);
            }}
            className="inline-flex items-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            New category
          </button>
        )}
      </header>

      <CatalogTabs />

      {notice !== null && (
        <div
          role="status"
          className="flex flex-wrap items-center justify-between gap-3 rounded-xl border border-emerald-200 bg-emerald-50 px-4 py-3 text-sm text-emerald-800"
        >
          <span>{notice}</span>
          <button
            type="button"
            onClick={() => {
              setNotice(null);
            }}
            className="font-semibold text-emerald-900 underline underline-offset-2"
          >
            Dismiss
          </button>
        </div>
      )}

      {actionError !== null && (
        <div
          role="alert"
          className="rounded-xl border border-rose-200 bg-rose-50 px-4 py-3 text-sm text-rose-800"
        >
          {actionError}
        </div>
      )}

      {formOpen && allCategoriesState.status === "error" && (
        <div
          role="alert"
          className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
        >
          <p>{allCategoriesState.message}</p>
          <button
            type="button"
            onClick={retryAllCategories}
            className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
          >
            Try loading categories again
          </button>
        </div>
      )}

      {formOpen && allCategoriesState.status === "loading" && (
        <div
          role="status"
          aria-live="polite"
          className="rounded-2xl border border-slate-200 bg-white p-6 text-sm font-medium text-slate-600 shadow-sm"
        >
          Loading category form...
        </div>
      )}

      {formOpen && allCategoriesState.status === "success" && (
        <CategoryForm
          key={editingCategory === null ? "new" : editingCategory.id}
          categories={allCategoriesState.categories}
          initialValues={
            editingCategory === null
              ? {
                  name: "",
                  slug: "",
                  description: "",
                  parent_id: "",
                  is_active: true,
                }
              : categoryToFormValues(editingCategory)
          }
          excludeCategoryId={editingCategory?.id}
          submitLabel={editingCategory === null ? "Create category" : "Save changes"}
          submittingLabel={editingCategory === null ? "Creating..." : "Saving..."}
          onSubmit={
            editingCategory === null
              ? handleCreate
              : (values) => handleUpdate(editingCategory.id, values)
          }
          onCancel={closeForm}
        />
      )}

      <CategoryFilterForm
        key={filterKey}
        initialSearch={query.search ?? ""}
        initialIsActive={query.isActive}
        hasActiveFilters={hasActiveFilters}
        onApplyFilters={handleApplyFilters}
        onClearAll={handleClearAll}
      />

      <section aria-labelledby="admin-category-results-heading" className="space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 id="admin-category-results-heading" className="sr-only">
              Category results
            </h2>
            <p aria-live="polite" className="text-sm font-medium text-slate-600">
              {categoriesState.status === "success"
                ? formatRecordCount(totalItems, "category", "categories")
                : categoriesState.status === "loading"
                  ? "Loading categories..."
                  : "Categories unavailable"}
            </p>
          </div>
          <CategorySortSelect
            sortBy={query.sortBy}
            sortOrder={query.sortOrder}
            onChange={handleSortChange}
          />
        </div>

        {categoriesState.status === "loading" && (
          <div role="status" aria-live="polite" className="space-y-3">
            {[0, 1, 2].map((item) => (
              <div
                key={item}
                className="h-16 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
              />
            ))}
          </div>
        )}

        {categoriesState.status === "error" && (
          <div
            role="alert"
            className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
          >
            <p>{categoriesState.message}</p>
            <button
              type="button"
              onClick={reloadCategories}
              className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
          </div>
        )}

        {categoriesState.status === "success" && categoriesState.categories.length === 0 && (
          <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
            {query.page > 1 && totalPages > 0 ? (
              <>
                <h2 className="text-lg font-semibold text-slate-900">This page has no categories</h2>
                <p className="mt-2 text-sm text-slate-600">
                  The category list has fewer pages than the one requested.
                </p>
                <button
                  type="button"
                  onClick={() => {
                    handlePageChange(1);
                  }}
                  className="mt-4 inline-flex rounded-lg bg-brand-600 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
                >
                  Return to first page
                </button>
              </>
            ) : (
              <>
                <h2 className="text-lg font-semibold text-slate-900">No categories found</h2>
                <p className="mt-2 text-sm text-slate-600">
                  {hasActiveFilters
                    ? "Try a different search term or adjust your filters."
                    : "Create the first category to organize products."}
                </p>
              </>
            )}
          </div>
        )}

        {categoriesState.status === "success" && categoriesState.categories.length > 0 && (
          <>
            <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
              <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                <caption className="sr-only">Administrative category list</caption>
                <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                  <tr>
                    <th scope="col" className="px-4 py-3">
                      Category
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Slug
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Parent
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Status
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Updated
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Actions
                    </th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100">
                  {categoriesState.categories.map((category) => {
                    const isConfirming = confirmingId === category.id;
                    const isDeleting = deletingId === category.id;
                    const parentLabel =
                      category.parent_id === null
                        ? "None"
                        : (parentNames.get(category.parent_id) ??
                          `Category #${String(category.parent_id)}`);
                    return (
                      <tr key={category.id} className="align-middle">
                        <td className="px-4 py-3">
                          <p className="font-semibold text-slate-900">{category.name}</p>
                          {category.description !== null && (
                            <p className="mt-0.5 max-w-md truncate text-xs text-slate-500">
                              {category.description}
                            </p>
                          )}
                        </td>
                        <td className="px-4 py-3 text-slate-600">{category.slug}</td>
                        <td className="px-4 py-3 text-slate-600">{parentLabel}</td>
                        <td className="px-4 py-3">
                          <StatusBadge active={category.is_active} />
                        </td>
                        <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                          {formatTimestamp(category.updated_at)}
                        </td>
                        <td className="px-4 py-3">
                          <div className="flex flex-wrap items-center justify-end gap-2">
                            <button
                              type="button"
                              onClick={() => {
                                setActionError(null);
                                setNotice(null);
                                setShowCreateForm(false);
                                setEditingCategory(category);
                              }}
                              aria-label={`Edit ${category.name}`}
                              className="rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
                            >
                              Edit
                            </button>
                            {isConfirming ? (
                              <>
                                <button
                                  type="button"
                                  disabled={isDeleting}
                                  onClick={() => {
                                    void handleDelete(category.id);
                                  }}
                                  aria-label={`Confirm delete ${category.name}`}
                                  className="rounded-lg bg-rose-700 px-3 py-1.5 text-xs font-semibold text-white transition-colors hover:bg-rose-800 disabled:cursor-not-allowed disabled:opacity-60"
                                >
                                  {isDeleting ? "Deleting..." : "Confirm delete"}
                                </button>
                                <button
                                  type="button"
                                  disabled={isDeleting}
                                  onClick={() => {
                                    setConfirmingId(null);
                                  }}
                                  className="rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
                                >
                                  Cancel
                                </button>
                              </>
                            ) : (
                              <button
                                type="button"
                                onClick={() => {
                                  setActionError(null);
                                  setConfirmingId(category.id);
                                }}
                                aria-label={`Delete ${category.name}`}
                                className="rounded-lg border border-rose-300 bg-white px-3 py-1.5 text-xs font-medium text-rose-700 transition-colors hover:border-rose-400 hover:bg-rose-50"
                              >
                                Delete
                              </button>
                            )}
                          </div>
                        </td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>

            {totalPages > 1 && (
              <nav
                aria-label="Category pagination"
                className="flex flex-wrap items-center justify-between gap-3 rounded-2xl border border-slate-200 bg-white px-4 py-3 shadow-sm"
              >
                <button
                  type="button"
                  disabled={query.page <= 1}
                  onClick={() => {
                    handlePageChange(query.page - 1);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                >
                  Previous
                </button>
                <p className="text-sm text-slate-600">
                  Page {query.page} of {totalPages}
                </p>
                <button
                  type="button"
                  disabled={query.page >= totalPages}
                  onClick={() => {
                    handlePageChange(query.page + 1);
                  }}
                  className="rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-50"
                >
                  Next
                </button>
              </nav>
            )}
          </>
        )}
      </section>
    </section>
  );
}
