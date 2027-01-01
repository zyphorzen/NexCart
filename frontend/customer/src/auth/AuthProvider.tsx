import { useCallback, useEffect, useMemo, useState, useSyncExternalStore, type ReactNode } from "react";

import { fetchCurrentUser, loginAccount, registerAccount } from "../api/auth";
import { ApiError } from "../api/errors";
import type { LoginInput, RegisterInput, User } from "../api/types";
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

  useEffect(() => {
    if (authSessionStore.getSession() === null) {
      return;
    }
    const controller = new AbortController();
    let active = true;

    const validateSession = async (): Promise<void> => {
      try {
        const response = await fetchCurrentUser(controller.signal);
        if (active) {
          authSessionStore.updateUser(response.data);
        }
      } catch (error: unknown) {
        if (!active || isAbortError(error)) {
          return;
        }
        if (error instanceof ApiError && error.code === "unauthorized" && authSessionStore.getSession() === null) {
          return;
        }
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
    authSessionStore.setSession(response.data);
  }, []);

  const register = useCallback(async (input: RegisterInput): Promise<void> => {
    const response = await registerAccount(input);
    authSessionStore.setSession(response.data);
  }, []);

  const logout = useCallback(async (): Promise<void> => {
    await terminateSession();
  }, []);

  const updateUser = useCallback((user: User): void => {
    authSessionStore.updateUser(user);
  }, []);

  const status: AuthStatus =
    session === null ? "unauthenticated" : initializing ? "initializing" : "authenticated";

  const value = useMemo<AuthContextValue>(
    () => ({
      status,
      user: session?.user ?? null,
      login,
      register,
      logout,
      updateUser,
    }),
    [status, session, login, register, logout, updateUser],
  );

  return <AuthContext.Provider value={value}>{children}</AuthContext.Provider>;
}
