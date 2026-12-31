import { apiClient } from "./index";
import type { ApiResponse, AuthSession, AuthTokens, LoginInput, RegisterInput, User } from "./types";

export function registerAccount(input: RegisterInput): Promise<ApiResponse<AuthSession>> {
  return apiClient.post<AuthSession>("/auth/register", input, {
    skipAuth: true,
    skipAuthRefresh: true,
  });
}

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
