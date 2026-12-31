import { useAuth } from "../auth/useAuth";
import { LogoutButton } from "../components/auth/LogoutButton";

export function AccountPage() {
  const { user } = useAuth();
  if (user === null) {
    return null;
  }

  return (
    <div className="mx-auto max-w-2xl space-y-6">
      <section className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm sm:p-8">
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Account</p>
        <h1 className="mt-2 text-2xl font-bold tracking-tight text-slate-900">Welcome, {user.full_name}</h1>
        <p className="mt-3 text-sm leading-6 text-slate-600">
          Your session is active. Profile, address, and order tools will appear here as your storefront grows.
        </p>

        <dl className="mt-6 grid gap-4 sm:grid-cols-2">
          <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
            <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Full name</dt>
            <dd className="mt-1 text-sm font-medium text-slate-900">{user.full_name}</dd>
          </div>
          <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
            <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Email address</dt>
            <dd className="mt-1 text-sm font-medium break-all text-slate-900">{user.email}</dd>
          </div>
          <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
            <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Phone number</dt>
            <dd className="mt-1 text-sm font-medium text-slate-900">{user.phone ?? "Not provided"}</dd>
          </div>
          <div className="rounded-xl border border-slate-200 bg-slate-50 px-4 py-3">
            <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">Account type</dt>
            <dd className="mt-1 text-sm font-medium capitalize text-slate-900">{user.role}</dd>
          </div>
        </dl>

        <div className="mt-6">
          <LogoutButton variant="primary" />
        </div>
      </section>
    </div>
  );
}
