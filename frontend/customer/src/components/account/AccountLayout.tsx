import { NavLink, Outlet } from "react-router-dom";

const navLinkClass = ({ isActive }: { isActive: boolean }): string =>
  `rounded-lg px-3 py-2 text-sm font-medium transition-colors ${
    isActive ? "bg-brand-50 text-brand-700" : "text-slate-700 hover:bg-slate-100"
  }`;

export function AccountLayout() {
  return (
    <div className="space-y-8">
      <header className="space-y-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Account</p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">My account</h1>
        </div>
        <nav aria-label="Account sections" className="flex flex-wrap gap-2">
          <NavLink to="/account" end className={navLinkClass}>
            Profile
          </NavLink>
          <NavLink to="/account/addresses" className={navLinkClass}>
            Addresses
          </NavLink>
          <NavLink to="/account/orders" className={navLinkClass}>
            Orders
          </NavLink>
        </nav>
      </header>
      <Outlet />
    </div>
  );
}
