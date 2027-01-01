import { apiClient } from "./index";
import type { ApiResponse, AuthSession, AuthTokens, LoginInput, User } from "./types";

export function loginAccount(input: LoginInput): Promise<ApiResponse<AuthSession>> {
  return apiClient.post<AuthSession>("/auth/login", input, {
    skipAuth: true,
    skipAuthRefresh: true,
  });
}

export function refreshTokens(refreshToken: string): Promise<ApiResponse<AuthTokens>> {
  return apiClient.post<AuthTokens>(
    "/auth/refresh",
    { refresh_token: refreshToken },
    {
      skipAuth: true,
      skipAuthRefresh: true,
    },
  );
}

export function logoutSession(refreshToken: string): Promise<ApiResponse<void>> {
  return apiClient.post<void>(
    "/auth/logout",
    { refresh_token: refreshToken },
    {
      skipAuthRefresh: true,
    },
  );
}

export function fetchCurrentUser(signal?: AbortSignal): Promise<ApiResponse<User>> {
  return apiClient.get<User>("/auth/me", signal === undefined ? {} : { signal });
}
