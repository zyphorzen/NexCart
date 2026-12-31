import { HealthStatusCard } from "../components/HealthStatusCard";
import { useHealthCheck } from "../hooks/useHealthCheck";

const highlights = [
  {
    title: "Catalog browsing",
    description: "Explore products with clear details, images, and pricing.",
  },
  {
    title: "Cart and checkout",
    description: "Keep your selections organized and check out with confidence.",
  },
  {
    title: "Order tracking",
    description: "Review every order and follow its progress from one place.",
  },
];

export function HomePage() {
  const { state, retry } = useHealthCheck();

  return (
    <div className="space-y-12">
      <section className="overflow-hidden rounded-3xl border border-brand-100 bg-linear-to-br from-white via-brand-50 to-brand-100 p-6 shadow-sm sm:p-10 lg:p-12">
        <div className="max-w-2xl">
          <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Welcome to NexCart</p>
          <h1 className="mt-3 text-3xl font-bold tracking-tight text-slate-900 sm:text-4xl lg:text-5xl">
            One storefront for every product you love.
          </h1>
          <p className="mt-4 text-base leading-7 text-slate-600 sm:text-lg">
            Browse the catalog, manage your cart, and keep track of every order from one responsive shopping
            experience.
          </p>
        </div>

        <div className="mt-10 grid gap-4 sm:grid-cols-3">
          {highlights.map((highlight) => (
            <article key={highlight.title} className="rounded-2xl border border-white/80 bg-white/80 p-5 shadow-sm">
              <h2 className="text-sm font-semibold text-slate-900">{highlight.title}</h2>
              <p className="mt-2 text-sm leading-6 text-slate-600">{highlight.description}</p>
            </article>
          ))}
        </div>
      </section>

      <HealthStatusCard state={state} onRetry={retry} />
    </div>
  );
}
