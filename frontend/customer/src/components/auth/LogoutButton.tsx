import { useState } from "react";

import { useAuth } from "../../auth/useAuth";

interface LogoutButtonProps {
  variant: "header" | "primary";
}

export function LogoutButton({ variant }: LogoutButtonProps) {
  const { logout } = useAuth();
  const [pending, setPending] = useState(false);

  const handleClick = async (): Promise<void> => {
    setPending(true);
    try {
      await logout();
    } finally {
      setPending(false);
    }
  };

  const className =
    variant === "header"
      ? "rounded-lg border border-slate-300 bg-white px-3 py-2 text-sm font-medium text-slate-700 transition-colors hover:border-slate-400 hover:bg-slate-50 disabled:cursor-not-allowed disabled:opacity-60"
      : "inline-flex items-center justify-center rounded-lg bg-brand-600 px-4 py-2.5 text-sm font-medium text-white transition-colors hover:bg-brand-700 disabled:cursor-not-allowed disabled:bg-brand-500";

  return (
    <button
      type="button"
      disabled={pending}
      onClick={() => {
        void handleClick();
      }}
      className={className}
    >
      {pending ? "Signing out..." : "Sign out"}
    </button>
  );
}
