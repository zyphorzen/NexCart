import type { UserRole } from "../../api/types";
import { formatUserRole } from "../../customers/format";

const roleClasses: Record<UserRole, string> = {
  customer: "bg-slate-100 text-slate-700 ring-slate-200",
  admin: "bg-indigo-50 text-indigo-700 ring-indigo-200",
};

interface UserRoleBadgeProps {
  role: UserRole;
}

export function UserRoleBadge({ role }: UserRoleBadgeProps) {
  return (
    <span
      className={`inline-flex items-center rounded-full px-2.5 py-0.5 text-xs font-semibold ring-1 ${roleClasses[role]}`}
    >
      {formatUserRole(role)}
    </span>
  );
}
