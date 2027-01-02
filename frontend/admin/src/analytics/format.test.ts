import { describe, expect, it } from "vitest";

import { formatAnalyticsCount } from "./format";

describe("analytics formatting", () => {
  it("formats counts with thousands separators", () => {
    expect(formatAnalyticsCount(0)).toBe("0");
    expect(formatAnalyticsCount(1234)).toBe("1,234");
    expect(formatAnalyticsCount(1000000)).toBe("1,000,000");
    expect(formatAnalyticsCount(Number.NaN)).toBe("NaN");
  });
});
