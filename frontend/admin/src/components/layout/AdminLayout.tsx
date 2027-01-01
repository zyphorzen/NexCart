import { Link, NavLink, Outlet } from "react-router-dom";

import { adminSections } from "../../admin/sections";
import { useAuth } from "../../auth/useAuth";
import { LogoutButton } from "../auth/LogoutButton";

const navLinkClass = ({ isActive }: { isActive: boolean }): string =>
  `block whitespace-nowrap rounded-lg px-3 py-2 text-sm font-medium transition-colors ${
    isActive ? "bg-slate-800 text-white" : "text-slate-300 hover:bg-slate-800/60 hover:text-white"
  }`;

export function AdminLayout() {
  const { user, hasPermission } = useAuth();
  const visibleSections = adminSections.filter((section) => hasPermission(section.permission));

  return (
    <div className="min-h-screen bg-slate-100 lg:flex">
      <a
        href="#main-content"
        className="sr-only focus:not-sr-only focus:fixed focus:top-4 focus:left-4 focus:z-50 focus:rounded-lg focus:bg-white focus:px-4 focus:py-2 focus:text-sm focus:font-medium focus:text-slate-900 focus:shadow-lg"
      >
        Skip to content
      </a>

      <aside className="border-b border-slate-800 bg-slate-900 text-slate-100 lg:min-h-screen lg:w-64 lg:shrink-0 lg:border-r lg:border-b-0">
        <div className="flex items-center gap-3 px-5 py-5">
          <span
            aria-hidden="true"
            className="flex size-9 items-center justify-center rounded-xl bg-brand-600 text-base font-bold text-white"
          >
            N
          </span>
          <div>
            <Link to="/" className="text-base font-semibold tracking-tight text-white">
              NexCart Admin
            </Link>
            <p className="text-xs text-slate-400">Operations console</p>
          </div>
        </div>

        <nav aria-label="Admin navigation" className="px-3 pb-4">
          <ul className="flex gap-1 overflow-x-auto lg:flex-col lg:overflow-visible">
            <li>
              <NavLink to="/" end className={navLinkClass}>
                Dashboard
              </NavLink>
            </li>
            {visibleSections.map((section) => (
              <li key={section.path}>
                <NavLink to={section.path} className={navLinkClass}>
                  {section.label}
                </NavLink>
              </li>
            ))}
          </ul>
        </nav>
      </aside>

      <div className="min-w-0 flex-1">
        <header className="border-b border-slate-200 bg-white">
          <div className="flex flex-wrap items-center justify-between gap-3 px-4 py-4 sm:px-6 lg:px-8">
            <div>
              <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">
                Administration
              </p>
              <p className="mt-0.5 text-sm font-medium text-slate-900">Store operations</p>
            </div>
            <div className="flex items-center gap-3">
              <div className="text-right">
                <p className="text-sm font-semibold text-slate-900">{user?.full_name ?? "Administrator"}</p>
                <p className="text-xs text-slate-500">{user?.email ?? ""}</p>
              </div>
              <LogoutButton />
            </div>
          </div>
        </header>

        <main id="main-content" className="px-4 py-8 sm:px-6 lg:px-8">
          <Outlet />
        </main>
      </div>
    </div>
  );
}
