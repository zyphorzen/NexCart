import { render, screen } from "@testing-library/react";
import userEvent from "@testing-library/user-event";
import { describe, expect, it, vi } from "vitest";

import { HealthStatusCard } from "./HealthStatusCard";

describe("HealthStatusCard", () => {
  it("renders loading, success, and error states", async () => {
    const onRetry = vi.fn();

    const { rerender } = render(<HealthStatusCard state={{ status: "loading" }} onRetry={onRetry} />);
    expect(screen.getByText("Checking API connectivity...")).toBeInTheDocument();

    rerender(
      <HealthStatusCard
        state={{ status: "success", health: { status: "ok", database: "up" } }}
        onRetry={onRetry}
      />,
    );
    expect(screen.getByText("Backend connected")).toBeInTheDocument();
    expect(screen.getByText(/API status: ok\. Database: up\./u)).toBeInTheDocument();

    rerender(
      <HealthStatusCard
        state={{ status: "error", message: "Unable to reach the server." }}
        onRetry={onRetry}
      />,
    );
    expect(screen.getByText("Backend unavailable")).toBeInTheDocument();
    expect(screen.getByText("Unable to reach the server.")).toBeInTheDocument();

    await userEvent.click(screen.getByRole("button", { name: "Try again" }));
    expect(onRetry).toHaveBeenCalledTimes(1);
  });
});
