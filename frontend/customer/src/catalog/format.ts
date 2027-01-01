const priceFormatter = new Intl.NumberFormat("en-US", {
  style: "currency",
  currency: "USD",
  minimumFractionDigits: 2,
  maximumFractionDigits: 2,
});

export function formatPrice(value: string): string {
  const amount = Number(value);
  if (!Number.isFinite(amount)) {
    return `$${value}`;
  }
  return priceFormatter.format(amount);
}

export function formatProductCount(count: number): string {
  return `${count} ${count === 1 ? "product" : "products"}`;
}
