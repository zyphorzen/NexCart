import { useState, type FormEvent } from "react";
import { Link, useSearchParams } from "react-router-dom";

import type { SortOrder, UserRole, UserSortField } from "../api/types";
import { formatRecordCount, formatTimestamp } from "../catalog/format";
import { StatusBadge } from "../components/catalog/StatusBadge";
import { UserRoleBadge } from "../components/customers/UserRoleBadge";
import {
  accountStatusOptions,
  adminCustomerSortOptions,
  customerSortOptionValue,
  hasActiveAdminCustomerFilters,
  parseAccountStatus,
  parseAdminCustomerSearchParams,
  parseAdminCustomerSortOption,
  parseUserRole,
  userRoleOptions,
} from "../customers/customerQuery";
import { formatOptionalPhone } from "../customers/format";
import { useAdminCustomers } from "../hooks/useAdminCustomers";

interface CustomerFilterValues {
  search: string;
  role: UserRole | undefined;
  isActive: boolean | undefined;
}

interface CustomerFilterFormProps {
  initialSearch: string;
  initialRole: UserRole | undefined;
  initialIsActive: boolean | undefined;
  hasActiveFilters: boolean;
  onApplyFilters: (values: CustomerFilterValues) => void;
  onClearAll: () => void;
}

function CustomerFilterForm({
  initialSearch,
  initialRole,
  initialIsActive,
  hasActiveFilters,
  onApplyFilters,
  onClearAll,
}: CustomerFilterFormProps) {
  const [searchValue, setSearchValue] = useState(initialSearch);
  const [roleValue, setRoleValue] = useState(initialRole ?? "");
  const [statusValue, setStatusValue] = useState(
    initialIsActive === undefined ? "" : initialIsActive ? "true" : "false",
  );

  const handleSubmit = (event: FormEvent<HTMLFormElement>): void => {
    event.preventDefault();
    onApplyFilters({
      search: searchValue.trim(),
      role: parseUserRole(roleValue === "" ? null : roleValue),
      isActive: parseAccountStatus(statusValue === "" ? null : statusValue),
    });
  };

  return (
    <form
      aria-label="Customer filters"
      onSubmit={handleSubmit}
      noValidate
      className="space-y-4 rounded-2xl border border-slate-200 bg-white p-5 shadow-sm"
    >
      <div>
        <h2 className="text-base font-semibold text-slate-900">Filters</h2>
        <p className="mt-1 text-sm text-slate-500">
          Search customer accounts by name or email, role, and status.
        </p>
      </div>

      <div className="grid gap-4 md:grid-cols-2 xl:grid-cols-4">
        <div className="space-y-1.5">
          <label htmlFor="admin-customer-search" className="block text-sm font-medium text-slate-800">
            Search customers
          </label>
          <input
            id="admin-customer-search"
            type="search"
            value={searchValue}
            onChange={(event) => {
              setSearchValue(event.target.value);
            }}
            maxLength={100}
            placeholder="Name or email address"
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm placeholder:text-slate-400 focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          />
        </div>

        <div className="space-y-1.5">
          <label htmlFor="admin-customer-role" className="block text-sm font-medium text-slate-800">
            Role
          </label>
          <select
            id="admin-customer-role"
            value={roleValue}
            onChange={(event) => {
              setRoleValue(event.target.value);
            }}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          >
            <option value="">All roles</option>
            {userRoleOptions.map((option) => (
              <option key={option.value} value={option.value}>
                {option.label}
              </option>
            ))}
          </select>
        </div>

        <div className="space-y-1.5">
          <label htmlFor="admin-customer-status" className="block text-sm font-medium text-slate-800">
            Account status
          </label>
          <select
            id="admin-customer-status"
            value={statusValue}
            onChange={(event) => {
              setStatusValue(event.target.value);
            }}
            className="block w-full rounded-xl border border-slate-300 bg-white px-3.5 py-2.5 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
          >
            <option value="">All statuses</option>
            {accountStatusOptions.map((option) => (
              <option key={option.value} value={option.value}>
                {option.label}
              </option>
            ))}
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

interface CustomerSortSelectProps {
  sortBy: UserSortField;
  sortOrder: SortOrder;
  onChange: (sortBy: UserSortField, sortOrder: SortOrder) => void;
}

function CustomerSortSelect({ sortBy, sortOrder, onChange }: CustomerSortSelectProps) {
  return (
    <div className="flex items-center gap-2">
      <label htmlFor="admin-customer-sort" className="text-sm font-medium text-slate-700">
        Sort by
      </label>
      <select
        id="admin-customer-sort"
        value={customerSortOptionValue(sortBy, sortOrder)}
        onChange={(event) => {
          const parsed = parseAdminCustomerSortOption(event.target.value);
          onChange(parsed.sortBy, parsed.sortOrder);
        }}
        className="rounded-xl border border-slate-300 bg-white px-3 py-2 text-sm text-slate-900 shadow-sm focus:border-brand-600 focus:ring-2 focus:ring-brand-100 focus:outline-none"
      >
        {adminCustomerSortOptions.map((option) => (
          <option key={option.value} value={option.value}>
            {option.label}
          </option>
        ))}
      </select>
    </div>
  );
}

export function CustomersPage() {
  const [searchParams, setSearchParams] = useSearchParams();
  const query = parseAdminCustomerSearchParams(searchParams);
  const { state: customersState, reload: reloadCustomers } = useAdminCustomers(query);

  const updateSearchParams = (mutate: (params: URLSearchParams) => void): void => {
    const next = new URLSearchParams(searchParams);
    mutate(next);
    next.delete("page");
    setSearchParams(next, { replace: true });
  };

  const handleApplyFilters = (values: CustomerFilterValues): void => {
    updateSearchParams((params) => {
      if (values.search.length === 0) {
        params.delete("search");
      } else {
        params.set("search", values.search);
      }
      if (values.role === undefined) {
        params.delete("role");
      } else {
        params.set("role", values.role);
      }
      if (values.isActive === undefined) {
        params.delete("is_active");
      } else {
        params.set("is_active", values.isActive ? "true" : "false");
      }
    });
  };

  const handleSortChange = (sortBy: UserSortField, sortOrder: SortOrder): void => {
    updateSearchParams((params) => {
      if (sortBy === "created_at" && sortOrder === "desc") {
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

  const hasActiveFilters = hasActiveAdminCustomerFilters(query);
  const filterKey = `${query.search ?? ""}|${query.role ?? ""}|${
    query.isActive === undefined ? "" : String(query.isActive)
  }`;
  const totalItems =
    customersState.status === "success"
      ? (customersState.pagination?.total_items ?? customersState.customers.length)
      : 0;
  const totalPages =
    customersState.status === "success" ? (customersState.pagination?.total_pages ?? 0) : 0;

  return (
    <section className="space-y-6">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">
          Operations
        </p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Customers</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Search customer accounts, review account details, and manage roles and account status.
        </p>
      </header>

      <CustomerFilterForm
        key={filterKey}
        initialSearch={query.search ?? ""}
        initialRole={query.role}
        initialIsActive={query.isActive}
        hasActiveFilters={hasActiveFilters}
        onApplyFilters={handleApplyFilters}
        onClearAll={handleClearAll}
      />

      <section aria-labelledby="admin-customer-results-heading" className="space-y-4">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 id="admin-customer-results-heading" className="sr-only">
              Customer results
            </h2>
            <p aria-live="polite" className="text-sm font-medium text-slate-600">
              {customersState.status === "success"
                ? formatRecordCount(totalItems, "customer", "customers")
                : customersState.status === "loading"
                  ? "Loading customers..."
                  : "Customers unavailable"}
            </p>
          </div>
          <CustomerSortSelect
            sortBy={query.sortBy}
            sortOrder={query.sortOrder}
            onChange={handleSortChange}
          />
        </div>

        {customersState.status === "loading" && (
          <div role="status" aria-live="polite" className="space-y-3">
            {[0, 1, 2].map((item) => (
              <div
                key={item}
                className="h-20 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
              />
            ))}
          </div>
        )}

        {customersState.status === "error" && (
          <div
            role="alert"
            className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
          >
            <p>{customersState.message}</p>
            <button
              type="button"
              onClick={reloadCustomers}
              className="mt-3 inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
          </div>
        )}

        {customersState.status === "success" && customersState.customers.length === 0 && (
          <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
            {query.page > 1 && totalPages > 0 ? (
              <>
                <h2 className="text-lg font-semibold text-slate-900">
                  This page has no customers
                </h2>
                <p className="mt-2 text-sm text-slate-600">
                  The customer list has fewer pages than the one requested.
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
                <h2 className="text-lg font-semibold text-slate-900">No customers found</h2>
                <p className="mt-2 text-sm text-slate-600">
                  {hasActiveFilters
                    ? "Try a different search, role, or account status."
                    : "Customer accounts will appear here after registration."}
                </p>
              </>
            )}
          </div>
        )}

        {customersState.status === "success" && customersState.customers.length > 0 && (
          <>
            <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
              <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
                <caption className="sr-only">Administrative customer list</caption>
                <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
                  <tr>
                    <th scope="col" className="px-4 py-3">
                      Customer
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Contact
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Role
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Status
                    </th>
                    <th scope="col" className="px-4 py-3">
                      Joined
                    </th>
                    <th scope="col" className="px-4 py-3 text-right">
                      Actions
                    </th>
                  </tr>
                </thead>
                <tbody className="divide-y divide-slate-100">
                  {customersState.customers.map((customer) => (
                    <tr key={customer.id} className="align-middle">
                      <td className="px-4 py-3">
                        <Link
                          to={`/customers/${String(customer.id)}`}
                          className="font-semibold text-slate-900 hover:text-brand-700"
                        >
                          {customer.full_name}
                        </Link>
                        <p className="text-xs break-all text-slate-500">{customer.email}</p>
                      </td>
                      <td className="px-4 py-3 whitespace-nowrap text-slate-600">
                        {formatOptionalPhone(customer.phone)}
                      </td>
                      <td className="px-4 py-3">
                        <UserRoleBadge role={customer.role} />
                      </td>
                      <td className="px-4 py-3">
                        <StatusBadge active={customer.is_active} />
                      </td>
                      <td className="px-4 py-3 text-xs whitespace-nowrap text-slate-500">
                        {formatTimestamp(customer.created_at)}
                      </td>
                      <td className="px-4 py-3 text-right">
                        <Link
                          to={`/customers/${String(customer.id)}`}
                          aria-label={`View customer #${customer.id}`}
                          className="inline-flex rounded-lg border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
                        >
                          View details
                        </Link>
                      </td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>

            {totalPages > 1 && (
              <nav
                aria-label="Customer pagination"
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
