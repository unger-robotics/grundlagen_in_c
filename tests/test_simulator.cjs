// ju -- 30-Dez-26 -- test_simulator.cjs
// Offline direkt per file:// testen. Benötigt Playwright mit Chromium.
const assert = require("node:assert/strict");
const { execFileSync } = require("node:child_process");
const path = require("node:path");
const { pathToFileURL } = require("node:url");
const { chromium } = require("playwright");

const project = path.resolve(__dirname, "..");
const home = pathToFileURL(path.join(project, "docs/amr-fahrsimulator.html")).href;
const demo = path.join(project, "bin/drive_loop_demo");

function checkRows(rows, extra) {
  const csv = execFileSync(demo, ["--csv", ...extra], { encoding: "utf8" }).trim().split("\n");
  const columns = csv.shift().split(",");
  assert.equal(rows.length, 201);
  assert.equal(csv.length, 200);
  assert.equal(rows[0].time_ms, 0);
  let left = 0, right = 0;
  csv.forEach((line, i) => {
    const values = line.split(",").map(Number);
    const row = Object.fromEntries(columns.map((k, j) => [k, values[j]]));
    const f = rows[i + 1];
    assert.equal(f.time_ms, (i + 1) * 20);
    assert.equal(f.age_ms, row.age_ms);
    assert.equal(f.enabled, Boolean(row.enabled));
    assert.equal(f.load_right, Boolean(row.load_right));
    left += row.left_ticks;
    right += row.right_ticks;
    assert.deepEqual(f.pi.ticks, [left, right]);
    assert.deepEqual(f.pi.pwm, [row.left_pwm, row.right_pwm]);
    assert.deepEqual(f.open.pwm, [row.open_pwm, row.open_pwm]);
    assert.equal(f.pi.v_mps, row.raw_mps);
    assert.ok(Math.abs(f.pi.yaw_rad - row.yaw_rad) < 1e-5);
    assert.ok(Math.abs(f.open.yaw_rad - row.open_yaw_rad) < 1e-5);
    for (const track of [f.pi, f.open]) {
      assert.ok([track.x_mm, track.y_mm, track.v_mps, track.yaw_rad].every(Number.isFinite));
    }
  });
  const end = rows.at(-1);
  if (!extra.length) {
    // Unabhängige Endlagen aus S02, Toleranz 1 µm.
    for (const [k, x, y] of [["pi", 329.1895, -13.563647], ["open", 324.69737, -58.424175]]) {
      assert.ok(Math.abs(end[k].x_mm - x) < .001 && Math.abs(end[k].y_mm - y) < .001);
    }
  } else {
    assert.ok(rows.every(f => Math.abs(f.pi.yaw_rad) < .005 && Math.abs(f.open.yaw_rad) < .005));
  }
}

async function test(browser) {
  const page = await browser.newPage({ viewport: { width: 1360, height: 900 }, offline: true });
  const errors = [];
  page.on("pageerror", e => errors.push(e.message));
  page.on("console", m => { if (m.type() === "error") errors.push(m.text()); });
  page.on("request", r => { if (/^https?:/.test(r.url())) errors.push(r.url()); });
  page.setDefaultTimeout(6000);
  const text = id => page.locator("#" + id).textContent();
  const click = id => page.locator("#" + id).click();
  const jump = ms => page.locator('[data-ms="' + ms + '"]').click();
  const seek = async ms => {
    await page.locator("#seek").evaluate((el, t) => {
      el.value = t / 20;
      el.dispatchEvent(new Event("input", { bubbles: true }));
    }, ms);
  };
  await page.goto(home);
  assert.equal(await page.getAttribute("#field", "data-renderer"), "three");
  const data = await page.evaluate(() => REG01);
  checkRows(data.loaded, []);
  checkRows(data.plain, ["--no-load"]);
  console.log("400 Encoderfenster gegen die C-Demo und beide Endlagen gegen S02 geprüft.");

  assert.equal(await text("pi-y"), "−13,6");
  assert.equal(await text("open-y"), "−58,4");
  const field = page.locator("#field");
  const endImage = await field.screenshot();
  await click("reset");
  assert.equal(await text("time"), "0,00");
  assert.ok(await page.isDisabled("#back"));
  assert.ok(!(await field.screenshot()).equals(endImage));
  await click("next");
  assert.equal(await text("time"), "0,02");
  await click("back");
  await jump(1200);
  assert.equal(await text("phase"), "Lastbeginn");
  await click("jump");
  assert.equal(await text("pi-pwm"), "135");
  assert.equal(await text("open-pwm"), "102");
  await click("load");
  assert.equal(await text("time"), "1,40");
  assert.equal(await text("pi-pwm"), "92");
  assert.equal(await text("open-pwm"), "102");
  await click("jump");
  assert.equal(await text("pi-pwm"), "135");
  await jump(2400);
  assert.equal(await text("open-yaw"), "−0,3015");
  await click("points");
  assert.equal(await page.locator("#markers circle").count(), 2);
  await click("open");
  assert.equal(await page.locator("#markers circle").count(), 1);
  await click("open");
  await click("points");
  await click("in");
  assert.ok(await page.isEnabled("#out"));
  await click("points");
  await click("reset");
  assert.equal(await page.locator("#markers circle").count(), 2);
  await seek(4000);
  assert.equal(await page.locator("#markers circle").count(), 2);
  await click("points");
  await click("fit");
  assert.ok(await page.isDisabled("#out"));

  await jump(3200);
  assert.equal(await text("age"), "250 ms");
  assert.equal(await text("can"), "Gesperrt");
  assert.equal(await text("pi-pwm"), "0");
  assert.equal(await text("pi-v"), "0,117");
  await click("back");
  assert.equal(await text("can"), "Freigegeben");
  await page.keyboard.press("ArrowRight");
  assert.equal(await text("can"), "Gesperrt");
  await page.locator("#chart").click({ position: { x: 28, y: 30 } });
  assert.equal(await text("time"), "0,00");
  await seek(4000);
  await page.selectOption("#speed", "0.5");
  await click("play");
  await page.waitForFunction(() => +document.querySelector("#seek").value > 1);
  await click("play");
  const hold = await text("time");
  await page.waitForTimeout(120);
  assert.equal(await text("time"), hold);
  await page.selectOption("#speed", "2");
  await click("play");
  await page.waitForFunction(() => document.getElementById("time").value === "4,00");
  assert.equal(await page.getAttribute("#play", "aria-label"), "Abspielen");
  await click("help");
  assert.ok(await page.isVisible("dialog"));
  await page.keyboard.press("Escape");
  assert.ok(await page.isHidden("dialog"));

  for (const width of [1440, 1024, 830, 690, 436, 390, 320]) {
    await page.setViewportSize({ width, height: 820 });
    await page.evaluate(() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve))));
    assert.ok(await page.evaluate(() => {
      const field = document.getElementById("field");
      const [points, zoom] = ["#points", ".zoom"].map(s => document.querySelector(s).getBoundingClientRect());
      return document.documentElement.scrollWidth <= innerWidth && field.clientHeight >= 250 &&
        (points.top > zoom.bottom || points.right <= zoom.left);
    }), "Breite " + width);
  }
  console.log("Three.js, Lastwechsel, Einzelschritte, Zeitachse, Spuren, Zoom und sieben Breiten geprüft.");
  // Dieselbe Seite ohne WebGL, ohne andere Renderpfade der Anwendung zu ersetzen.
  await page.addInitScript(() => {
    const get = HTMLCanvasElement.prototype.getContext;
    HTMLCanvasElement.prototype.getContext = function(type, ...rest) {
      return type === "webgl2" ? null : get.call(this, type, ...rest);
    };
  });
  await page.reload();
  assert.equal(await page.getAttribute("#field", "data-renderer"), "2d");
  await seek(1400);
  assert.equal(await text("pi-pwm"), "135");
  assert.deepEqual(errors, []);
  console.log("2D-Ersatzansicht geprüft. Keine externen Anfragen und keine Browserfehler.");
}

(async () => {
  const browser = await chromium.launch({
    executablePath: process.env.CHROMIUM_PATH,
    args: ["--use-angle=swiftshader", "--enable-unsafe-swiftshader"]
  });
  try { await test(browser); } finally { await browser.close(); }
})().catch(err => { console.error(err); process.exitCode = 1; });
