import { useCallback, useEffect, useMemo, useState, useSyncExternalStore, type ReactNode } from "react";

import { fetchCurrentUser, loginAccount } from "../api/auth";
import { fetchAdminAccess } from "../api/authorization";
import { ApiError } from "../api/errors";
import type { AdminAccess, AdminPermission, LoginInput } from "../api/types";
import { AuthContext, type AuthContextValue, type AuthStatus } from "./authContext";
import { terminateSession } from "./runtime";
import { authSessionStore } from "./sessionStore";

interface AuthProviderProps {
  children: ReactNode;
}

function isAbortError(error: unknown): boolean {
  return error instanceof Error && error.name === "AbortError";
}

export function AuthProvider({ children }: AuthProviderProps) {
  const session = useSyncExternalStore(
    authSessionStore.subscribe,
    authSessionStore.getSnapshot,
    authSessionStore.getSnapshot,
  );
  const [initializing, setInitializing] = useState(() => authSessionStore.getSession() !== null);
  const [verifyingLogin, setVerifyingLogin] = useState(false);
  const [storedAccess, setStoredAccess] = useState<AdminAccess | null>(null);

  useEffect(() => {
    if (authSessionStore.getSession() === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;

    const validateSession = async (): Promise<void> => {
      try {
        const userResponse = await fetchCurrentUser(controller.signal);
        if (!active) {
          return;
        }
        if (userResponse.data.role !== "admin") {
          authSessionStore.clear();
          return;
        }
        authSessionStore.updateUser(userResponse.data);
        const accessResponse = await fetchAdminAccess(controller.signal);
        if (!active) {
          return;
        }
        setStoredAccess(accessResponse.data);
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        authSessionStore.clear();
      } finally {
        if (active) {
          setInitializing(false);
        }
      }
    };

    void validateSession();
    return () => {
      active = false;
      controller.abort();
    };
  }, []);

  const login = useCallback(async (input: LoginInput): Promise<void> => {
    const response = await loginAccount(input);
    const sessionData = response.data;
    if (sessionData.user.role !== "admin") {
      throw new ApiError("This account does not have admin access.", {
        status: 403,
        code: "forbidden",
      });
    }
    setVerifyingLogin(true);
    authSessionStore.setSession(sessionData);
    try {
      const accessResponse = await fetchAdminAccess();
      setStoredAccess(accessResponse.data);
    } catch (error: unknown) {
      authSessionStore.clear();
      setStoredAccess(null);
      throw error;
    } finally {
      setVerifyingLogin(false);
    }
  }, []);

  const logout = useCallback(async (): Promise<void> => {
    setStoredAccess(null);
    await terminateSession();
  }, []);

  const access = session === null ? null : storedAccess;

  const hasPermission = useCallback(
    (permission: AdminPermission): boolean =>
      access !== null && access.permissions.includes(permission),
    [access],
  );

  const status: AuthStatus =
    session === null
      ? "unauthenticated"
      : initializing || verifyingLogin
        ? "initializing"
        : "authenticated";

  const value = useMemo<AuthContextValue>(
    () => ({
      status,
      user: session?.user ?? null,
      access,
      login,
      logout,
      hasPermission,
    }),
    [status, session, access, login, logout, hasPermission],
  );

  return <AuthContext.Provider value={value}>{children}</AuthContext.Provider>;
}
