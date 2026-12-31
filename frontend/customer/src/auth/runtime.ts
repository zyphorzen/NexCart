import { apiClient } from "../api";
import { logoutSession, refreshTokens } from "../api/auth";
import { ApiError } from "../api/errors";
import { authSessionStore } from "./sessionStore";

let refreshInFlight: Promise<string | null> | null = null;

function isRejectedRefresh(error: unknown): boolean {
  return error instanceof ApiError && error.status === 401;
}

export function refreshCurrentSession(): Promise<string | null> {
  if (refreshInFlight !== null) {
    return refreshInFlight;
  }
  refreshInFlight = (async () => {
    const refreshToken = authSessionStore.getRefreshToken();
    if (refreshToken === null) {
      return null;
    }
    try {
      const response = await refreshTokens(refreshToken);
      authSessionStore.updateTokens(response.data);
      return response.data.access_token;
    } catch (error: unknown) {
      if (isRejectedRefresh(error)) {
        authSessionStore.clear();
      }
      return null;
    } finally {
      refreshInFlight = null;
    }
  })();
  return refreshInFlight;
}

export async function terminateSession(): Promise<void> {
  try {
    const refreshToken = authSessionStore.getRefreshToken();
    if (refreshToken !== null) {
      try {
        await logoutSession(refreshToken);
      } catch (error: unknown) {
        if (isRejectedRefresh(error)) {
          const refreshedToken = await refreshCurrentSession();
          const rotatedRefreshToken = authSessionStore.getRefreshToken();
          if (refreshedToken !== null && rotatedRefreshToken !== null) {
            await logoutSession(rotatedRefreshToken);
          }
        }
      }
    }
  } catch {
    return;
  } finally {
    authSessionStore.clear();
  }
}

apiClient.setAccessTokenProvider(() => authSessionStore.getAccessToken());
apiClient.setTokenRefreshHandler(refreshCurrentSession);
apiClient.setAuthenticationFailureHandler(() => {
  authSessionStore.clear();
});
