interface LowStockBadgeProps {
  isLowStock: boolean;
}

export function LowStockBadge({ isLowStock }: LowStockBadgeProps) {
  return (
    <span
      className={`inline-flex rounded-full px-2.5 py-0.5 text-xs font-medium ${
        isLowStock ? "bg-amber-100 text-amber-800" : "bg-emerald-100 text-emerald-800"
      }`}
    >
      {isLowStock ? "Low stock" : "Healthy"}
    </span>
  );
}
