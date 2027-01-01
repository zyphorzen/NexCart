import type { ReactNode } from "react";
import { Link } from "react-router-dom";

import type { AdminPermission } from "../../api/types";
import { useAuth } from "../../auth/useAuth";

interface RequirePermissionProps {
  permission: AdminPermission;
  children: ReactNode;
}

export function RequirePermission({ permission, children }: RequirePermissionProps) {
  const { hasPermission } = useAuth();

  if (!hasPermission(permission)) {
    return (
      <section className="mx-auto max-w-xl rounded-2xl border border-amber-200 bg-amber-50 p-8 text-center shadow-sm">
        <p className="text-xs font-semibold tracking-[0.2em] text-amber-700 uppercase">
          Administration
        </p>
        <h1 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">Access denied</h1>
        <p className="mt-3 text-sm leading-6 text-slate-700">
          Your administrator account does not include permission to view this module.
        </p>
        <Link
          to="/"
          className="mt-6 inline-flex items-center rounded-lg bg-slate-900 px-4 py-2.5 text-sm font-semibold text-white transition-colors hover:bg-slate-800"
        >
          Back to dashboard
        </Link>
      </section>
    );
  }

  return <>{children}</>;
}
