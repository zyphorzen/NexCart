const countFormatter = new Intl.NumberFormat("en-US", {
  maximumFractionDigits: 0,
});

export function formatAnalyticsCount(value: number): string {
  if (!Number.isFinite(value)) {
    return String(value);
  }
  return countFormatter.format(value);
}
