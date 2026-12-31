function resolveApiBaseUrl(rawValue: unknown): string {
  if (typeof rawValue !== "string") {
    return "/api/v1";
  }
  const trimmed = rawValue.trim();
  if (trimmed.length === 0) {
    return "/api/v1";
  }
  if (!trimmed.startsWith("/") && !/^https?:\/\//u.test(trimmed)) {
    throw new Error("VITE_API_BASE_URL must be a relative path or an HTTP(S) URL.");
  }
  return trimmed.replace(/\/+$/u, "");
}

export const env = Object.freeze({
  apiBaseUrl: resolveApiBaseUrl(import.meta.env.VITE_API_BASE_URL),
});
