import type { AuthSession, AuthTokens, User, UserRole } from "../api/types";

export const AUTH_STORAGE_KEY = "nexcart.admin.session";

export interface KeyValueStorage {
  getItem(key: string): string | null;
  setItem(key: string, value: string): void;
  removeItem(key: string): void;
}

export interface StoredAuthSession {
  accessToken: string;
  refreshToken: string;
  tokenType: string;
  expiresAt: number;
  user: User;
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null && !Array.isArray(value);
}

function isUserRole(value: unknown): value is UserRole {
  return value === "customer" || value === "admin";
}

function parseUser(value: unknown): User | null {
  if (!isRecord(value)) {
    return null;
  }
  const { id, email, full_name, phone, role, is_active, email_verified_at, created_at, updated_at } = value;
  if (typeof id !== "number" || !Number.isInteger(id) || id < 1) {
    return null;
  }
  if (typeof email !== "string" || typeof full_name !== "string" || !isUserRole(role)) {
    return null;
  }
  if (phone !== null && typeof phone !== "string") {
    return null;
  }
  if (typeof is_active !== "boolean") {
    return null;
  }
  if (email_verified_at !== null && typeof email_verified_at !== "string") {
    return null;
  }
  if (typeof created_at !== "string" || typeof updated_at !== "string") {
    return null;
  }
  return {
    id,
    email,
    full_name,
    phone,
    role,
    is_active,
    email_verified_at,
    created_at,
    updated_at,
  };
}

function parseStoredSession(raw: string | null): StoredAuthSession | null {
  if (raw === null) {
    return null;
  }
  try {
    const parsed: unknown = JSON.parse(raw);
    if (!isRecord(parsed)) {
      return null;
    }
    const { accessToken, refreshToken, tokenType, expiresAt } = parsed;
    if (typeof accessToken !== "string" || accessToken.length === 0) {
      return null;
    }
    if (typeof refreshToken !== "string" || refreshToken.length === 0) {
      return null;
    }
    if (typeof tokenType !== "string" || tokenType.length === 0) {
      return null;
    }
    if (typeof expiresAt !== "number" || !Number.isFinite(expiresAt)) {
      return null;
    }
    const user = parseUser(parsed.user);
    if (user === null || user.role !== "admin") {
      return null;
    }
    return { accessToken, refreshToken, tokenType, expiresAt, user };
  } catch {
    return null;
  }
}

function expiryFromSeconds(expiresIn: number, now: number): number {
  const safeSeconds = Number.isFinite(expiresIn) ? Math.max(0, expiresIn) : 0;
  return now + safeSeconds * 1000;
}

function toStoredSession(session: AuthSession, now: number): StoredAuthSession {
  return {
    accessToken: session.access_token,
    refreshToken: session.refresh_token,
    tokenType: session.token_type,
    expiresAt: expiryFromSeconds(session.expires_in, now),
    user: session.user,
  };
}

function resolveBrowserStorage(): KeyValueStorage | null {
  if (typeof window === "undefined") {
    return null;
  }
  try {
    return window.localStorage;
  } catch {
    return null;
  }
}

export class AuthSessionStore {
  private readonly storage: KeyValueStorage | null;
  private readonly key: string;
  private current: StoredAuthSession | null;
  private readonly listeners = new Set<() => void>();

  constructor(storage: KeyValueStorage | null, key: string = AUTH_STORAGE_KEY) {
    this.storage = storage;
    this.key = key;
    this.current = this.read();
  }

  readonly getSnapshot = (): StoredAuthSession | null => this.current;

  readonly subscribe = (listener: () => void): (() => void) => {
    this.listeners.add(listener);
    return () => {
      this.listeners.delete(listener);
    };
  };

  getSession(): StoredAuthSession | null {
    return this.current;
  }

  getAccessToken(): string | null {
    return this.current?.accessToken ?? null;
  }

  getRefreshToken(): string | null {
    return this.current?.refreshToken ?? null;
  }

  setSession(session: AuthSession, now: number = Date.now()): void {
    this.current = toStoredSession(session, now);
    this.write();
    this.emit();
  }

  updateTokens(tokens: AuthTokens, now: number = Date.now()): void {
    if (this.current === null) {
      return;
    }
    this.current = {
      ...this.current,
      accessToken: tokens.access_token,
      refreshToken: tokens.refresh_token,
      tokenType: tokens.token_type,
      expiresAt: expiryFromSeconds(tokens.expires_in, now),
    };
    this.write();
    this.emit();
  }

  updateUser(user: User): void {
    if (this.current === null) {
      return;
    }
    this.current = { ...this.current, user };
    this.write();
    this.emit();
  }

  clear(): void {
    const hadSession = this.current !== null;
    this.current = null;
    this.remove();
    if (hadSession) {
      this.emit();
    }
  }

  private read(): StoredAuthSession | null {
    if (this.storage === null) {
      return null;
    }
    let raw: string | null;
    try {
      raw = this.storage.getItem(this.key);
    } catch {
      return null;
    }
    const session = parseStoredSession(raw);
    if (raw !== null && session === null) {
      this.remove();
    }
    return session;
  }

  private write(): void {
    if (this.storage === null || this.current === null) {
      return;
    }
    try {
      this.storage.setItem(this.key, JSON.stringify(this.current));
    } catch {
      return;
    }
  }

  private remove(): void {
    if (this.storage === null) {
      return;
    }
    try {
      this.storage.removeItem(this.key);
    } catch {
      return;
    }
  }

  private emit(): void {
    for (const listener of [...this.listeners]) {
      listener();
    }
  }
}

export const authSessionStore = new AuthSessionStore(resolveBrowserStorage());
