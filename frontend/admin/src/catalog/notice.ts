export function noticeFromLocationState(state: unknown): string | null {
  if (typeof state !== "object" || state === null) {
    return null;
  }
  const notice = (state as { notice?: unknown }).notice;
  if (typeof notice !== "string") {
    return null;
  }
  const trimmed = notice.trim();
  return trimmed.length > 0 ? trimmed : null;
}
