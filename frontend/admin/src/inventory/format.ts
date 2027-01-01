const quantityFormatter = new Intl.NumberFormat("en-US", {
  maximumFractionDigits: 0,
});

export function formatQuantity(value: number): string {
  if (!Number.isFinite(value)) {
    return String(value);
  }
  return quantityFormatter.format(value);
}

export function formatAdjustmentDelta(value: number): string {
  if (value > 0) {
    return `+${formatQuantity(value)}`;
  }
  return formatQuantity(value);
}
