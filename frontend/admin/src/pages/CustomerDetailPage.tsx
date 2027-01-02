import { useState } from "react";
import { Link, useParams } from "react-router-dom";

import { updateAdminUser } from "../api/users";
import type { UpdateUserInput, User } from "../api/types";
import { useAuth } from "../auth/useAuth";
import { authSessionStore } from "../auth/sessionStore";
import { formatTimestamp } from "../catalog/format";
import { parsePositiveInteger } from "../catalog/productQuery";
import { StatusBadge } from "../components/catalog/StatusBadge";
import { UserRoleBadge } from "../components/customers/UserRoleBadge";
import { CustomerAccountForm } from "../components/customers/CustomerAccountForm";
import { formatOptionalPhone } from "../customers/format";
import { useAdminCustomer } from "../hooks/useAdminCustomer";

export function CustomerDetailPage() {
  const params = useParams();
  const { user: currentUser } = useAuth();
  const rawId = params.id;
  const customerId = rawId === undefined ? null : (parsePositiveInteger(rawId) ?? null);
  const { state: customerState, retry: retryCustomer, replaceCustomer } =
    useAdminCustomer(customerId);
  const [notice, setNotice] = useState<string | null>(null);

  const handleUpdate = async (input: UpdateUserInput): Promise<User> => {
    if (customerId === null) {
      throw new Error("Missing customer id.");
    }
    const response = await updateAdminUser(customerId, input);
    replaceCustomer(response.data);
    if (currentUser !== null && response.data.id === currentUser.id) {
      authSessionStore.updateUser(response.data);
    }
    setNotice("Account updated.");
    return response.data;
  };

  const invalidCustomer = customerId === null || customerState.status === "not_found";
  const customerError = customerState.status === "error" ? customerState.message : null;
  const loading =
    !invalidCustomer && customerError === null && customerState.status === "loading";
  const customer = customerState.status === "success" ? customerState.customer : null;
  const isSelf = customer !== null && currentUser !== null && customer.id === currentUser.id;

  return (
    <section className="space-y-6">
      <header className="flex flex-wrap items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">
            Customers
          </p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">
            Customer details
          </h1>
          <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
            Review account information, update contact details, and manage roles and access.
          </p>
        </div>
        <Link
          to="/customers"
          className="inline-flex items-center rounded-lg border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50"
        >
          Back to customers
        </Link>
      </header>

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

      {invalidCustomer && (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h2 className="text-xl font-bold tracking-tight text-slate-900">Customer not found</h2>
          <p className="mt-2 text-sm text-slate-600">
            This account does not exist or could not be loaded.
          </p>
          <Link
            to="/customers"
            className="mt-5 inline-flex rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-brand-700"
          >
            Back to customers
          </Link>
        </div>
      )}

      {customerError !== null && (
        <div
          role="alert"
          className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800"
        >
          <p>{customerError}</p>
          <div className="mt-3 flex flex-wrap gap-3">
            <button
              type="button"
              onClick={retryCustomer}
              className="inline-flex rounded-lg bg-rose-700 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-rose-800"
            >
              Try again
            </button>
            <Link
              to="/customers"
              className="inline-flex rounded-lg border border-rose-300 bg-white px-3 py-2 text-sm font-medium text-rose-800 transition-colors hover:bg-rose-100"
            >
              Back to customers
            </Link>
          </div>
        </div>
      )}

      {loading && (
        <div
          role="status"
          aria-live="polite"
          className="rounded-2xl border border-slate-200 bg-white p-8 text-sm font-medium text-slate-600 shadow-sm"
        >
          Loading customer details...
        </div>
      )}

      {customer !== null && (
        <>
          <section
            aria-labelledby="customer-summary-heading"
            className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
          >
            <div className="flex flex-wrap items-start justify-between gap-4">
              <div>
                <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">
                  Account
                </p>
                <h2
                  id="customer-summary-heading"
                  className="mt-1 text-2xl font-bold tracking-tight text-slate-900"
                >
                  Customer #{customer.id}
                </h2>
                <p className="mt-1 text-sm text-slate-600">
                  Joined {formatTimestamp(customer.created_at)}
                </p>
              </div>
              <div className="flex flex-wrap items-center gap-2">
                <UserRoleBadge role={customer.role} />
                <StatusBadge active={customer.is_active} />
              </div>
            </div>

            <dl className="mt-5 grid gap-4 sm:grid-cols-2 xl:grid-cols-3">
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Full name
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {customer.full_name}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Email address
                </dt>
                <dd className="mt-1 text-sm font-semibold break-all text-slate-900">
                  {customer.email}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Phone
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {formatOptionalPhone(customer.phone)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Email verified
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {customer.email_verified_at === null
                    ? "Not verified"
                    : formatTimestamp(customer.email_verified_at)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Customer since
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {formatTimestamp(customer.created_at)}
                </dd>
              </div>
              <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
                <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">
                  Last updated
                </dt>
                <dd className="mt-1 text-sm font-semibold text-slate-900">
                  {formatTimestamp(customer.updated_at)}
                </dd>
              </div>
            </dl>
          </section>

          <CustomerAccountForm user={customer} isSelf={isSelf} onSubmit={handleUpdate} />
        </>
      )}
    </section>
  );
}
