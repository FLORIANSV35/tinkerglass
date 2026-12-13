// The text another mod leaves for the analog picture, drawn over it, on the host.
// Run: pnpm test (or tsx --test mods/analog/test/overlay.test.ts)
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import { rmSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { linuxC } from "../../../host/testing.ts";
import { tmpDir } from "../../../host/leftovers.ts";

const { after, before, test } = linuxC;
const DIR = resolve(dirname(fileURLToPath(import.meta.url)));
const FONT = join(DIR, "../../../device/lib/ui/font/osd.tgf");
const BIN = tmpDir("tg-overlay-");

before(() => {
  execFileSync("cc", ["-O1", "-Wall", "-Wextra", "-std=gnu11", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
    "-o", join(BIN, "overlay_test"), join(DIR, "overlay_test.c")], { stdio: "inherit" });
});
after(() => rmSync(BIN, { recursive: true, force: true }));

test("the text is drawn in its cells, white with a dark edge, and nothing else is touched", () => {
  const r = spawnSync(join(BIN, "overlay_test"), [FONT, BIN], { encoding: "utf8" });
  assert.equal(r.status, 0, `the C test failed:\n${r.stdout ?? ""}${r.stderr ?? ""}`);
});
