import type { UserRole } from "../api/types";

export function formatUserRole(role: UserRole): string {
  return role === "admin" ? "Administrator" : "Customer";
}

export function formatAccountStatus(isActive: boolean): string {
  return isActive ? "Active" : "Inactive";
}

export function formatOptionalPhone(phone: string | null): string {
  return phone === null || phone.length === 0 ? "Not provided" : phone;
}
