import { Link, useLocation } from "react-router-dom";

import { useAuth } from "../../auth/useAuth";

const tabClass = (isActive: boolean): string =>
  `border-b-2 px-4 py-2.5 text-sm font-semibold transition-colors ${
    isActive
      ? "border-brand-600 text-brand-700"
      : "border-transparent text-slate-600 hover:border-slate-300 hover:text-slate-900"
  }`;

export function CatalogTabs() {
  const { hasPermission } = useAuth();
  const location = useLocation();
  const isOnCategories = location.pathname.startsWith("/products/categories");
  const isOnProducts = location.pathname.startsWith("/products") && !isOnCategories;

  return (
    <nav aria-label="Catalog sections" className="flex flex-wrap gap-2 border-b border-slate-200">
      <Link
        to="/products"
        className={tabClass(isOnProducts)}
        aria-current={isOnProducts ? "page" : undefined}
      >
        Products
      </Link>
      {hasPermission("manage_categories") && (
        <Link
          to="/products/categories"
          className={tabClass(isOnCategories)}
          aria-current={isOnCategories ? "page" : undefined}
        >
          Categories
        </Link>
      )}
    </nav>
  );
}
