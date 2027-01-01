import type { HealthCheckState } from "../hooks/useHealthCheck";

interface HealthStatusCardProps {
  state: HealthCheckState;
  onRetry: () => void;
}

export function HealthStatusCard({ state, onRetry }: HealthStatusCardProps) {
  const indicatorClass =
    state.status === "success"
      ? "bg-emerald-500"
      : state.status === "error"
        ? "bg-rose-500"
        : "bg-amber-400";

  return (
    <section
      aria-labelledby="service-status-heading"
      className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm"
    >
      <div className="flex items-start justify-between gap-4">
        <div>
          <p className="text-xs font-semibold tracking-[0.2em] text-slate-500 uppercase">Platform</p>
          <h2 id="service-status-heading" className="mt-1 text-lg font-semibold text-slate-900">
            Service status
          </h2>
        </div>
        <span aria-hidden="true" className={`mt-1 size-3 rounded-full ${indicatorClass}`} />
      </div>

      <div className="mt-4" aria-live="polite">
        {state.status === "loading" && <p className="text-sm text-slate-600">Checking API connectivity...</p>}

        {state.status === "success" && (
          <div className="space-y-1">
            <p className="text-sm font-medium text-emerald-700">Backend connected</p>
            <p className="text-sm text-slate-600">
              API status: {state.health.status}. Database: {state.health.database}.
            </p>
          </div>
        )}

        {state.status === "error" && (
          <div className="space-y-3">
            <p className="text-sm font-medium text-rose-700">Backend unavailable</p>
            <p className="text-sm text-slate-600">{state.message}</p>
            <button
              type="button"
              onClick={onRetry}
              className="inline-flex items-center rounded-lg bg-slate-900 px-4 py-2 text-sm font-medium text-white transition-colors hover:bg-slate-800"
            >
              Try again
            </button>
          </div>
        )}
      </div>
    </section>
  );
}
