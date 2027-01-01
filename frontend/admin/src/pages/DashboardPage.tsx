import { Link } from "react-router-dom";

import { formatPermissionLabel } from "../admin/permissions";
import { adminSections } from "../admin/sections";
import { useAuth } from "../auth/useAuth";
import { HealthStatusCard } from "../components/HealthStatusCard";
import { useHealthCheck } from "../hooks/useHealthCheck";

export function DashboardPage() {
  const { user, access, hasPermission } = useAuth();
  const { state: healthState, retry: retryHealth } = useHealthCheck();
  const visibleSections = adminSections.filter((section) => hasPermission(section.permission));

  return (
    <div className="space-y-8">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Overview</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Dashboard</h1>
        <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
          Welcome{user === null ? "" : `, ${user.full_name}`}. Monitor platform health and move into the
          administration modules available to your account.
        </p>
      </header>

      <div className="grid gap-6 lg:grid-cols-2">
        <section aria-labelledby="admin-account-heading" className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm">
          <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">Account</p>
          <h2 id="admin-account-heading" className="mt-1 text-lg font-semibold text-slate-900">
            Administrator profile
          </h2>
          <dl className="mt-4 grid gap-4 sm:grid-cols-2">
            <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
              <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Full name</dt>
              <dd className="mt-1 text-sm font-medium text-slate-900">{user?.full_name ?? "Administrator"}</dd>
            </div>
            <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
              <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Email address</dt>
              <dd className="mt-1 text-sm font-medium break-all text-slate-900">{user?.email ?? ""}</dd>
            </div>
            <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
              <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Role</dt>
              <dd className="mt-1 text-sm font-medium capitalize text-slate-900">{user?.role ?? "admin"}</dd>
            </div>
            <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
              <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Permissions</dt>
              <dd className="mt-1 text-sm font-medium text-slate-900">
                {access === null ? "Unavailable" : access.permissions.length}
              </dd>
            </div>
          </dl>
        </section>

        <HealthStatusCard state={healthState} onRetry={retryHealth} />
      </div>

      <section aria-labelledby="admin-permissions-heading" className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm">
        <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">Authorization</p>
        <h2 id="admin-permissions-heading" className="mt-1 text-lg font-semibold text-slate-900">
          Granted permissions
        </h2>
        {access === null || access.permissions.length === 0 ? (
          <p className="mt-3 text-sm text-slate-600">No administrative permissions are available.</p>
        ) : (
          <ul className="mt-4 flex flex-wrap gap-2">
            {access.permissions.map((permission) => (
              <li
                key={permission}
                className="rounded-full border border-slate-200 bg-slate-50 px-3 py-1 text-xs font-medium text-slate-700"
              >
                {formatPermissionLabel(permission)}
              </li>
            ))}
          </ul>
        )}
      </section>

      <section aria-labelledby="admin-workspace-heading">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Workspace</p>
          <h2 id="admin-workspace-heading" className="mt-1 text-2xl font-bold tracking-tight text-slate-900">
            Administration modules
          </h2>
        </div>

        {visibleSections.length === 0 ? (
          <p className="mt-4 rounded-2xl border border-slate-200 bg-white p-6 text-sm text-slate-600 shadow-sm">
            Additional administration modules will appear as your account receives permissions.
          </p>
        ) : (
          <ul className="mt-5 grid gap-4 sm:grid-cols-2 xl:grid-cols-3">
            {visibleSections.map((section) => (
              <li key={section.path}>
                <Link
                  to={section.path}
                  className="block h-full rounded-2xl border border-slate-200 bg-white p-5 shadow-sm transition-colors hover:border-brand-300 hover:bg-brand-50/40"
                >
                  <h3 className="text-base font-semibold text-slate-900">{section.label}</h3>
                  <p className="mt-2 text-sm leading-6 text-slate-600">{section.description}</p>
                  <p className="mt-3 text-xs font-medium text-slate-500">
                    {section.available === true ? "Available now" : section.phase}
                  </p>
                </Link>
              </li>
            ))}
          </ul>
        )}
      </section>
    </div>
  );
}
