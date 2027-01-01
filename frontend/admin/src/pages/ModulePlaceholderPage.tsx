interface ModulePlaceholderPageProps {
  title: string;
  description: string;
  phase: string;
}

export function ModulePlaceholderPage({ title, description, phase }: ModulePlaceholderPageProps) {
  return (
    <section className="max-w-3xl space-y-5">
      <header>
        <p className="text-xs font-semibold tracking-[0.2em] text-brand-700 uppercase">Admin module</p>
        <h1 className="mt-2 text-3xl font-bold tracking-tight text-slate-900">{title}</h1>
        <p className="mt-3 text-sm leading-6 text-slate-600 sm:text-base">{description}</p>
      </header>
      <div className="rounded-2xl border border-slate-200 bg-white p-6 shadow-sm">
        <p className="text-sm text-slate-600">
          This administration module is scheduled for implementation in {phase}.
        </p>
      </div>
    </section>
  );
}
