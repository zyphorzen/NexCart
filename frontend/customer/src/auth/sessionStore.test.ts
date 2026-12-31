import { describe, expect, it, vi } from "vitest";

import type { AuthSession, AuthTokens, User } from "../api/types";
import { AUTH_STORAGE_KEY, AuthSessionStore, type KeyValueStorage } from "./sessionStore";

const user: User = {
  id: 12,
  email: "buyer@example.com",
  full_name: "Budi Buyer",
  phone: "+1 555 0100",
  role: "customer",
  is_active: true,
  email_verified_at: null,
  created_at: "2026-01-01T00:00:00Z",
  updated_at: "2026-01-01T00:00:00Z",
};

const session: AuthSession = {
  token_type: "Bearer",
  access_token: "access-1",
  refresh_token: "refresh-1",
  expires_in: 900,
  user,
};

function createMemoryStorage(initial: Record<string, string> = {}): KeyValueStorage {
  const values = new Map<string, string>(Object.entries(initial));
  return {
    getItem: (key) => values.get(key) ?? null,
    setItem: (key, value) => {
      values.set(key, value);
    },
    removeItem: (key) => {
      values.delete(key);
    },
  };
}

describe("AuthSessionStore", () => {
  it("persists sessions with absolute expiry and reloads them", () => {
    const storage = createMemoryStorage();
    const store = new AuthSessionStore(storage);
    store.setSession(session, 1_000);

    const raw = storage.getItem(AUTH_STORAGE_KEY);
    expect(raw).not.toBeNull();
    expect(JSON.parse(raw ?? "{}")).toMatchObject({
      accessToken: "access-1",
      refreshToken: "refresh-1",
      tokenType: "Bearer",
      expiresAt: 901_000,
      user: { id: 12, email: "buyer@example.com" },
    });

    const restored = new AuthSessionStore(storage);
    expect(restored.getAccessToken()).toBe("access-1");
    expect(restored.getRefreshToken()).toBe("refresh-1");
    expect(restored.getSnapshot()?.user).toEqual(user);
  });

  it("updates rotated tokens and user details while notifying subscribers", () => {
    const storage = createMemoryStorage();
    const store = new AuthSessionStore(storage);
    const listener = vi.fn();
    const unsubscribe = store.subscribe(listener);
    store.setSession(session, 1_000);

    const rotated: AuthTokens = {
      token_type: "Bearer",
      access_token: "access-2",
      refresh_token: "refresh-2",
      expires_in: 600,
    };
    store.updateTokens(rotated, 2_000);
    expect(listener).toHaveBeenCalledTimes(2);
    expect(store.getSnapshot()?.expiresAt).toBe(602_000);
    expect(store.getAccessToken()).toBe("access-2");

    const updatedUser = { ...user, full_name: "Budi Updated" };
    store.updateUser(updatedUser);
    expect(store.getSnapshot()?.user.full_name).toBe("Budi Updated");
    expect(store.getSnapshot()?.refreshToken).toBe("refresh-2");

    store.clear();
    expect(store.getSession()).toBeNull();
    expect(storage.getItem(AUTH_STORAGE_KEY)).toBeNull();
    unsubscribe();
    store.updateTokens(rotated, 3_000);
    expect(listener).toHaveBeenCalledTimes(4);
  });

  it("discards malformed or incomplete persisted sessions", () => {
    const malformedStorage = createMemoryStorage({ [AUTH_STORAGE_KEY]: "not-json" });
    const malformedStore = new AuthSessionStore(malformedStorage);
    expect(malformedStore.getSession()).toBeNull();
    expect(malformedStorage.getItem(AUTH_STORAGE_KEY)).toBeNull();

    const incompleteStorage = createMemoryStorage({
      [AUTH_STORAGE_KEY]: JSON.stringify({
        accessToken: "access-1",
        refreshToken: "refresh-1",
        tokenType: "Bearer",
        expiresAt: 1000,
        user: { id: 1, email: "buyer@example.com" },
      }),
    });
    const incompleteStore = new AuthSessionStore(incompleteStorage);
    expect(incompleteStore.getSession()).toBeNull();
    expect(incompleteStorage.getItem(AUTH_STORAGE_KEY)).toBeNull();
  });
});
