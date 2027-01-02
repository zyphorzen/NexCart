import { Link } from "react-router-dom";

import { formatAnalyticsCount } from "../analytics/format";
import { useAuth } from "../auth/useAuth";
import { formatPrice } from "../catalog/format";
import type { AnalyticsReport } from "../api/types";
import { OrderStatusBadge } from "../components/orders/OrderStatusBadge";
import { PaymentStatusBadge } from "../components/orders/PaymentStatusBadge";
import { useAnalyticsReport } from "../hooks/useAnalyticsReport";

interface MetricCardProps {
  label: string;
  value: string;
  hint?: string;
  tone?: "default" | "warning" | "danger";
}

const toneClasses: Record<NonNullable<MetricCardProps["tone"]>, string> = {
  default: "text-slate-900",
  warning: "text-amber-700",
  danger: "text-rose-700",
};

function MetricCard({ label, value, hint, tone = "default" }: MetricCardProps) {
  return (
    <div className="rounded-2xl border border-slate-200 bg-slate-50 px-4 py-4">
      <dt className="text-xs font-medium tracking-wide text-slate-500 uppercase">{label}</dt>
      <dd className={`mt-1 text-2xl font-bold tracking-tight ${toneClasses[tone]}`}>{value}</dd>
      {hint !== undefined && <p className="mt-1 text-xs text-slate-500">{hint}</p>}
    </div>
  );
}

function SalesOverviewSection({ report }: { report: AnalyticsReport }) {
  const sales = report.sales_overview;
  return (
    <section aria-labelledby="analytics-sales-heading" className="space-y-4">
      <div>
        <h2 id="analytics-sales-heading" className="text-xl font-bold tracking-tight text-slate-900">
          Sales overview
        </h2>
        <p className="mt-1 text-sm text-slate-600">
          Gross sales exclude cancelled orders and represent order totals before payment status.
        </p>
      </div>
      <dl className="grid gap-4 sm:grid-cols-2 xl:grid-cols-5">
        <MetricCard label="Gross sales" value={formatPrice(sales.gross_sales)} />
        <MetricCard label="Average order value" value={formatPrice(sales.average_order_value)} />
        <MetricCard label="Total orders" value={formatAnalyticsCount(sales.total_orders)} />
        <MetricCard label="Items sold" value={formatAnalyticsCount(sales.total_items_sold)} />
        <MetricCard label="Total customers" value={formatAnalyticsCount(sales.total_customers)} />
      </dl>
    </section>
  );
}

function PaymentBreakdownTable({ report }: { report: AnalyticsReport }) {
  return (
    <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
      <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
        <caption className="sr-only">Payment statistics by status</caption>
        <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
          <tr>
            <th scope="col" className="px-4 py-3">Payment status</th>
            <th scope="col" className="px-4 py-3 text-right">Payments</th>
            <th scope="col" className="px-4 py-3 text-right">Total amount</th>
          </tr>
        </thead>
        <tbody className="divide-y divide-slate-100">
          {report.payment_statistics.map((entry) => (
            <tr key={entry.status} className="align-middle">
              <td className="px-4 py-3"><PaymentStatusBadge status={entry.status} /></td>
              <td className="px-4 py-3 text-right text-slate-600">
                {formatAnalyticsCount(entry.payment_count)}
              </td>
              <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                {formatPrice(entry.total_amount)}
              </td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function RevenueSection({ report }: { report: AnalyticsReport }) {
  const revenue = report.revenue;
  return (
    <section aria-labelledby="analytics-revenue-heading" className="space-y-4">
      <div>
        <h2 id="analytics-revenue-heading" className="text-xl font-bold tracking-tight text-slate-900">
          Revenue statistics
        </h2>
        <p className="mt-1 text-sm text-slate-600">
          Revenue reflects recorded payment statuses across all orders.
        </p>
      </div>
      <dl className="grid gap-4 sm:grid-cols-2 xl:grid-cols-4">
        <MetricCard label="Paid revenue" value={formatPrice(revenue.paid_revenue)} />
        <MetricCard label="Paid payments" value={formatAnalyticsCount(revenue.paid_payment_count)} />
        <MetricCard label="Pending revenue" value={formatPrice(revenue.pending_revenue)} />
        <MetricCard label="Refunded amount" value={formatPrice(revenue.refunded_amount)} />
      </dl>
      <PaymentBreakdownTable report={report} />
    </section>
  );
}

function OrderStatisticsSection({ report }: { report: AnalyticsReport }) {
  return (
    <section aria-labelledby="analytics-orders-heading" className="space-y-4">
      <div>
        <h2 id="analytics-orders-heading" className="text-xl font-bold tracking-tight text-slate-900">
          Order statistics
        </h2>
        <p className="mt-1 text-sm text-slate-600">
          Order counts and totals by fulfillment status.
        </p>
      </div>
      <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
        <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
          <caption className="sr-only">Order statistics by status</caption>
          <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
            <tr>
              <th scope="col" className="px-4 py-3">Order status</th>
              <th scope="col" className="px-4 py-3 text-right">Orders</th>
              <th scope="col" className="px-4 py-3 text-right">Total amount</th>
            </tr>
          </thead>
          <tbody className="divide-y divide-slate-100">
            {report.order_statistics.map((entry) => (
              <tr key={entry.status} className="align-middle">
                <td className="px-4 py-3"><OrderStatusBadge status={entry.status} /></td>
                <td className="px-4 py-3 text-right text-slate-600">
                  {formatAnalyticsCount(entry.order_count)}
                </td>
                <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                  {formatPrice(entry.total_amount)}
                </td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    </section>
  );
}

function InventoryStatisticsSection({ report }: { report: AnalyticsReport }) {
  const inventory = report.inventory_statistics;
  return (
    <section aria-labelledby="analytics-inventory-heading" className="space-y-4">
      <div>
        <h2 id="analytics-inventory-heading" className="text-xl font-bold tracking-tight text-slate-900">
          Inventory statistics
        </h2>
        <p className="mt-1 text-sm text-slate-600">
          Current stock position across the catalog, including low and out-of-stock items.
        </p>
      </div>
      <dl className="grid gap-4 sm:grid-cols-2 xl:grid-cols-4">
        <MetricCard label="Total products" value={formatAnalyticsCount(inventory.total_products)} />
        <MetricCard label="Active products" value={formatAnalyticsCount(inventory.active_products)} />
        <MetricCard label="On hand" value={formatAnalyticsCount(inventory.total_on_hand)} />
        <MetricCard label="Reserved" value={formatAnalyticsCount(inventory.total_reserved)} />
        <MetricCard label="Available" value={formatAnalyticsCount(inventory.total_available)} />
        <MetricCard
          label="Low stock products"
          value={formatAnalyticsCount(inventory.low_stock_products)}
          tone={inventory.low_stock_products > 0 ? "warning" : "default"}
        />
        <MetricCard
          label="Out of stock products"
          value={formatAnalyticsCount(inventory.out_of_stock_products)}
          tone={inventory.out_of_stock_products > 0 ? "danger" : "default"}
        />
        <MetricCard label="Inventory value" value={formatPrice(inventory.inventory_value)} />
      </dl>
    </section>
  );
}

function ProductPerformanceSection({
  report,
  canManageProducts,
}: {
  report: AnalyticsReport;
  canManageProducts: boolean;
}) {
  const products = report.product_performance;
  return (
    <section aria-labelledby="analytics-products-heading" className="space-y-4">
      <div>
        <h2 id="analytics-products-heading" className="text-xl font-bold tracking-tight text-slate-900">
          Product performance
        </h2>
        <p className="mt-1 text-sm text-slate-600">
          Top products ranked by units sold in non-cancelled orders.
        </p>
      </div>
      {products.length === 0 ? (
        <div className="rounded-2xl border border-slate-200 bg-white p-8 text-center shadow-sm">
          <h3 className="text-lg font-semibold text-slate-900">No product sales yet</h3>
          <p className="mt-2 text-sm text-slate-600">
            Top-selling products will appear here after orders are placed.
          </p>
        </div>
      ) : (
        <div className="overflow-x-auto rounded-2xl border border-slate-200 bg-white shadow-sm">
          <table className="min-w-full divide-y divide-slate-200 text-left text-sm">
            <caption className="sr-only">Top product performance</caption>
            <thead className="bg-slate-50 text-xs font-semibold tracking-wide text-slate-500 uppercase">
              <tr>
                <th scope="col" className="px-4 py-3">Rank</th>
                <th scope="col" className="px-4 py-3">Product</th>
                <th scope="col" className="px-4 py-3 text-right">Units sold</th>
                <th scope="col" className="px-4 py-3 text-right">Revenue</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-slate-100">
              {products.map((product, index) => (
                <tr key={product.product_id} className="align-middle">
                  <td className="px-4 py-3 font-semibold text-slate-500">#{index + 1}</td>
                  <td className="px-4 py-3">
                    {canManageProducts ? (
                      <Link
                        to={`/products/${String(product.product_id)}/edit`}
                        className="font-semibold text-slate-900 hover:text-brand-700"
                      >
                        {product.product_name}
                      </Link>
                    ) : (
                      <span className="font-semibold text-slate-900">{product.product_name}</span>
                    )}
                    <p className="text-xs text-slate-500">SKU: {product.product_sku}</p>
                  </td>
                  <td className="px-4 py-3 text-right text-slate-600">
                    {formatAnalyticsCount(product.units_sold)}
                  </td>
                  <td className="px-4 py-3 text-right font-medium whitespace-nowrap text-slate-900">
                    {formatPrice(product.revenue)}
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </section>
  );
}

function ReportSections({
  report,
  canManageProducts,
}: {
  report: AnalyticsReport;
  canManageProducts: boolean;
}) {
  return (
    <>
      <SalesOverviewSection report={report} />
      <RevenueSection report={report} />
      <OrderStatisticsSection report={report} />
      <InventoryStatisticsSection report={report} />
      <ProductPerformanceSection report={report} canManageProducts={canManageProducts} />
    </>
  );
}

export function AnalyticsPage() {
  const { hasPermission } = useAuth();
  const { state, reload } = useAnalyticsReport();
  const canManageProducts = hasPermission("manage_products");
  return (
    <section className="space-y-8">
      <header className="flex flex-wrap items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">
            Insights
          </p>
          <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">Analytics</h1>
          <p className="mt-3 max-w-2xl text-sm leading-6 text-slate-600 sm:text-base">
            Track sales, revenue, orders, product performance, and inventory health.
          </p>
        </div>
        <button
          type="button"
          onClick={reload}
          disabled={state.status === "loading"}
          className="rounded-lg border border-slate-300 bg-white px-4 py-2.5 text-sm font-medium text-slate-700 disabled:opacity-60"
        >
          Refresh
        </button>
      </header>
      {state.status === "loading" && (
        <div role="status" aria-live="polite" className="space-y-3">
          <p className="text-sm font-medium text-slate-600">Loading analytics...</p>
          <div className="grid gap-4 sm:grid-cols-2 xl:grid-cols-4">
            {[0, 1, 2, 3].map((item) => (
              <div
                key={item}
                className="h-24 animate-pulse rounded-2xl border border-slate-200 bg-slate-100"
              />
            ))}
          </div>
        </div>
      )}

      {state.status === "error" && (
        <div role="alert" className="rounded-2xl border border-rose-200 bg-rose-50 p-5 text-sm text-rose-800">
          <p>{state.message}</p>
          <button
            type="button"
            onClick={reload}
            className="mt-3 rounded-lg bg-rose-700 px-3 py-2 font-medium text-white"
          >
            Try again
          </button>
        </div>
      )}

      {state.status === "success" && (
        <ReportSections report={state.report} canManageProducts={canManageProducts} />
      )}
    </section>
  );
}
