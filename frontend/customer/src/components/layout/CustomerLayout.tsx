import { Link, NavLink, Outlet } from "react-router-dom";

import { useAuth } from "../../auth/useAuth";
import { CartProvider } from "../../cart/CartProvider";
import { useCart } from "../../cart/useCart";
import { LogoutButton } from "../auth/LogoutButton";

export function CustomerLayout() {
  return (
    <CartProvider>
      <CustomerLayoutContent />
    </CartProvider>
  );
}

function CustomerLayoutContent() {
  const { status, user } = useAuth();
  const { state: cartState } = useCart();
  const cartCount = cartState.status === "ready" ? cartState.cart.total_quantity : 0;

  return (
    <div className="flex min-h-screen flex-col">
      <a
        href="#main-content"
        className="sr-only focus:not-sr-only focus:fixed focus:top-4 focus:left-4 focus:z-50 focus:rounded-lg focus:bg-white focus:px-4 focus:py-2 focus:text-sm focus:font-medium focus:text-brand-700 focus:shadow-lg"
      >
        Skip to content
      </a>

      <header className="border-b border-slate-200 bg-white/90 backdrop-blur">
        <div className="mx-auto flex max-w-6xl flex-wrap items-center justify-between gap-3 px-4 py-4 sm:px-6 lg:px-8">
          <div className="flex items-center gap-4">
            <Link to="/" className="inline-flex items-center gap-3 rounded-lg">
              <span
                aria-hidden="true"
                className="flex size-9 items-center justify-center rounded-xl bg-brand-600 text-base font-bold text-white"
              >
                N
              </span>
              <span className="text-lg font-semibold tracking-tight text-slate-900">NexCart</span>
            </Link>
            <nav aria-label="Primary" className="flex items-center gap-1">
              <NavLink
                to="/products"
                className={({ isActive }) =>
                  `rounded-lg px-3 py-2 text-sm font-medium transition-colors ${
                    isActive ? "bg-brand-50 text-brand-700" : "text-slate-700 hover:bg-slate-100"
                  }`
                }
              >
                Products
              </NavLink>
              <NavLink
                to="/cart"
                className={({ isActive }) =>
                  `inline-flex items-center rounded-lg px-3 py-2 text-sm font-medium transition-colors ${
                    isActive ? "bg-brand-50 text-brand-700" : "text-slate-700 hover:bg-slate-100"
                  }`
                }
              >
                Cart
                {cartCount > 0 && (
                  <span className="ml-1.5 inline-flex min-w-5 items-center justify-center rounded-full bg-brand-600 px-1.5 py-0.5 text-xs font-semibold text-white">
                    {cartCount}
                  </span>
                )}
              </NavLink>
            </nav>
          </div>

          <div className="flex items-center gap-3">
            <span className="hidden rounded-full border border-slate-200 bg-slate-50 px-3 py-1 text-xs font-medium text-slate-600 xl:inline-flex">
              Customer storefront
            </span>

            <nav aria-label="Account" className="flex items-center gap-2 sm:gap-3">
              {status === "initializing" && (
                <span aria-live="polite" className="text-sm text-slate-500">
                  Loading account...
                </span>
              )}
              {status === "authenticated" && user !== null && (
                <>
                  <NavLink
                    to="/account"
                    className={({ isActive }) =>
                      `max-w-40 truncate rounded-lg px-3 py-2 text-sm font-medium transition-colors sm:max-w-52 ${
                        isActive ? "bg-brand-50 text-brand-700" : "text-slate-700 hover:bg-slate-100"
                      }`
                    }
                  >
                    {user.full_name}
                  </NavLink>
                  <LogoutButton variant="header" />
                </>
              )}
              {status === "unauthenticated" && (
                <>
                  <Link
                    to="/login"
                    className="rounded-lg px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:bg-slate-100"
                  >
                    Sign in
                  </Link>
                  <Link
                    to="/register"
                    className="rounded-lg bg-brand-600 px-3 py-2 text-sm font-medium text-white transition-colors hover:bg-brand-700"
                  >
                    Create account
                  </Link>
                </>
              )}
            </nav>
          </div>
        </div>
      </header>

      <main id="main-content" className="flex-1">
        <div className="mx-auto max-w-6xl px-4 py-10 sm:px-6 lg:px-8 lg:py-14">
          <Outlet />
        </div>
      </main>

      <footer className="border-t border-slate-200 bg-white">
        <div className="mx-auto max-w-6xl px-4 py-6 text-sm text-slate-500 sm:px-6 lg:px-8">
          &copy; {new Date().getFullYear()} NexCart. All rights reserved.
        </div>
      </footer>
    </div>
  );
}
