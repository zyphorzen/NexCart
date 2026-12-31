import { Navigate, Outlet, useLocation } from "react-router-dom";

import { useAuth } from "../../auth/useAuth";

export function ProtectedRoute() {
  const { status } = useAuth();
  const location = useLocation();

  if (status === "initializing") {
    return (
      <section
        aria-live="polite"
        className="mx-auto max-w-xl rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm"
      >
        <p className="text-sm font-medium text-slate-600">Restoring your session...</p>
      </section>
    );
  }

  if (status === "unauthenticated") {
    const returnPath = `${location.pathname}${location.search}${location.hash}`;
    return <Navigate to="/login" replace state={{ from: returnPath }} />;
  }

  return <Outlet />;
}
