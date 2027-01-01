import { createContext } from "react";

import type { AdminAccess, LoginInput, User } from "../api/types";

export type AuthStatus = "initializing" | "authenticated" | "unauthenticated";

export interface AuthContextValue {
  status: AuthStatus;
  user: User | null;
  access: AdminAccess | null;
  login: (input: LoginInput) => Promise<void>;
  logout: () => Promise<void>;
  hasPermission: (permission: AdminAccess["permissions"][number]) => boolean;
}

export const AuthContext = createContext<AuthContextValue | null>(null);
