import { apiClient, type QueryValue } from "./index";
import type {
  AdminUserListQuery,
  ApiResponse,
  UpdateUserInput,
  User,
} from "./types";

function toQueryRecord(query: AdminUserListQuery): Record<string, QueryValue> {
  const record: Record<string, QueryValue> = {};
  if (query.page !== undefined) {
    record.page = query.page;
  }
  if (query.per_page !== undefined) {
    record.per_page = query.per_page;
  }
  if (query.search !== undefined) {
    record.search = query.search;
  }
  if (query.role !== undefined) {
    record.role = query.role;
  }
  if (query.is_active !== undefined) {
    record.is_active = query.is_active;
  }
  if (query.sort_by !== undefined) {
    record.sort_by = query.sort_by;
  }
  if (query.sort_order !== undefined) {
    record.sort_order = query.sort_order;
  }
  return record;
}

export function fetchAdminUsers(
  query: AdminUserListQuery = {},
  signal?: AbortSignal,
): Promise<ApiResponse<User[]>> {
  const options = {
    query: toQueryRecord(query),
    ...(signal === undefined ? {} : { signal }),
  };
  return apiClient.get<User[]>("/admin/users", options);
}

export function fetchAdminUser(
  userId: number,
  signal?: AbortSignal,
): Promise<ApiResponse<User>> {
  return apiClient.get<User>(
    "/admin/users/" + String(userId),
    signal === undefined ? {} : { signal },
  );
}

export function updateAdminUser(
  userId: number,
  input: UpdateUserInput,
): Promise<ApiResponse<User>> {
  return apiClient.patch<User>("/admin/users/" + String(userId), input);
}
