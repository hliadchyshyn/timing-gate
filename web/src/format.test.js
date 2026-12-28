import assert from "node:assert";
import test from "node:test";
import { formatRunning, formatTime } from "./format.js";

// Same cases as panel() in test/core_test.cpp: phone and panel must agree.
test("hundredths match the finish panel", () => {
  const cases = { 2507: "2.51", 2504: "2.50", 2505: "2.51", 2996: "3.00", 12034: "12.03" };
  for (const [ms, text] of Object.entries(cases)) assert.equal(formatTime(+ms), text);
});

test("the running clock never shows a tenth too early", () => {
  assert.equal(formatRunning(1999), "1.9");
});
