import { Navigate, Outlet, useLocation } from "react-router-dom";

import { useAuth } from "../../auth/useAuth";

export function ProtectedRoute() {
  const { status, user } = useAuth();
  const location = useLocation();

  if (status === "initializing") {
    return (
      <section className="flex min-h-screen items-center justify-center bg-slate-100 px-4">
        <div
          aria-live="polite"
          className="w-full max-w-md rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm"
        >
          <p className="text-sm font-medium text-slate-600">Checking your admin session...</p>
        </div>
      </section>
    );
  }

  if (status === "unauthenticated" || user === null || user.role !== "admin") {
    const returnPath = `${location.pathname}${location.search}${location.hash}`;
    return <Navigate to="/login" replace state={{ from: returnPath }} />;
  }

  return <Outlet />;
}
