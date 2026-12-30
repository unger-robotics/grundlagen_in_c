// ju -- 30-Dez-26 -- simulator.js
// Der Browser wählt abgeschlossene Fenster aus. Er integriert keine Fahrbahn.
(() => {
  "use strict";
  const get = id => document.getElementById(id);
  const number = (value, digits) => {
    const magnitude = Math.abs(value).toFixed(digits);
    return (value < 0 && +magnitude ? "−" : "") + magnitude.replace(".", ",");
  };
  if (typeof REG01 === "undefined" || typeof createDriveView !== "function") {
    get("error").hidden = false;
    get("error").textContent = "Die lokalen Dateien fehlen. Bitte im Projektordner make simulator ausführen und die Seite neu laden.";
    return;
  }
  const { period_ms: period, loaded, plain } = REG01;
  const last = loaded.length - 1;
  const play = get("play"), seek = get("seek"), speed = get("speed"), load = get("load");
  const guide = get("guide"), chart = get("chart");
  const map = createDriveView(get("field"), REG01);
  const visible = { pi: true, open: true };
  let run = loaded, index = last, frame = 0, origin, startTime, tempo = 1;
  let chartWidth, chartHeight, currentNote;
  seek.max = last;
  const chartX = i => 28 + (chartWidth - 37) * i / last;
  const chartY = pwm => chartHeight - 22 - (chartHeight - 32) * pwm / 160;

  // Die gestrichelte Vorsteuerung und die Regelung teilen sich eine Skala.
  function drawChart() {
    chartWidth = chart.clientWidth;
    chartHeight = chart.clientHeight;
    if (!chartWidth || !chartHeight) return;
    const axis = chartHeight - 22;
    const x = ms => chartX(ms / period);
    let svg = load.checked
      ? `<rect x="${x(1200)}" y="7" width="${x(2400) - x(1200)}" height="${axis - 7}" fill="#fdf2de"/>`
      : "";
    for (const n of [0, 80, 160]) {
      svg += `<path d="M28 ${chartY(n)}H${chartX(last)}" stroke="#dce4ef"/>
              <text x="23" y="${chartY(n) + 4}" fill="#64748c" text-anchor="end">${n}</text>`;
    }
    for (let s = 0; s <= 4; s++) {
      svg += `<text x="${x(s*1000)}" y="${axis + 17}" text-anchor="middle" fill="#64748c">${s}${s === 4 ? "s" : ""}</text>`;
    }
    svg += `<path d="M${x(3200)} 7V${axis}" stroke="#d54a5c" stroke-dasharray="3 4"/>`;
    for (const key of ["pi", "open"]) {
      // Eine PWM bleibt bis zum nächsten Regelschritt gültig.
      let path = "M28 " + chartY(0);
      run.forEach((f, i) => { path += "H" + chartX(i).toFixed(2) + "V" + chartY(f[key].pwm[1]).toFixed(2); });
      svg += `<path d="${path}" stroke="${key === "pi" ? "#0876d8" : "#df821b"}"
               stroke-width="1.8" ${key === "open" ? 'stroke-dasharray="5 3"' : ""}/>`;
    }
    chart.innerHTML = svg + `<g id="cursor"><path d="M0 5V${axis}" stroke="#263952" stroke-width="1.5"/>
      <circle id="point-pi" r="4" fill="#0876d8" stroke="white" stroke-width="1.5"/>
      <circle id="point-open" r="3" fill="#df821b" stroke="white"/></g>`;
    moveCursor();
  }
  function moveCursor() {
    get("cursor").setAttribute("transform", "translate(" + chartX(index) + " 0)");
    for (const k of ["pi", "open"]) get("point-" + k).setAttribute("cy", chartY(run[index][k].pwm[1]));
  }

  const lessons = {
    start: ["Anfahren", "Welche der beiden Fahrspuren wird bei zusätzlicher Last nach rechts abweichen?",
      "Beide Antriebe folgen derselben Sollrampe. Nur die PI-Regelung berücksichtigt die gemessenen Raddrehzahlen.", 1400],
    begin: ["Lastbeginn", "Wann kommt die Last im Regler an?",
      "Bis 1,20 s laufen beide Antriebe ohne Last. Erst das Fenster bis 1,22 s liefert die ersten Radimpulse unter Last.", 1400],
    load: ["Last rechts", "Wie reagiert das rechte Rad?",
      "Die rechte Raddrehzahl fällt. Die PI-Regelung erhöht die Motor-PWM. Die Vorsteuerung bleibt bei 102 von 255 Schritten.", 2400],
    release: ["Lastende", "Was passiert nach der Entlastung?",
      "Das Fenster bis 2,40 s war das letzte mit Last. Die Räder beschleunigen unterschiedlich. Beobachte den Gierwinkel bis zur Sperre.", 3200],
    recover: ["Entlastet", "Warum bleibt ein Versatz?",
      "Die PI-Regler gleichen die Raddrehzahlen an. Die bisherige Abweichung von der geraden Bahn geht in keinen der Regler ein.", 3200],
    coast: ["Ausrollen", "Warum fährt der Roboter trotz PWM null weiter?",
      "Das letzte Abstandstelegramm ist zu alt. CAN-01 sperrt die Antriebe. Wegen der Motorträgheit liefern die Encoder weiterhin Impulse.", 4000],
    end: ["Fahrtende", "Wie viel hilft die Radregelung?",
      "Beide Fahrten enden rechts der Sollbahn. Der PI-Regler verringert die Abweichung, weil er die zusätzliche Last am rechten Rad ausgleicht.", 1400],
    plain: ["Ohne Last", "Wie wirkt sich die Zusatzlast aus?",
      "Schalte die Last zum selben Zeitpunkt ein und vergleiche die Spuren. Die Last verändert die erreichbare Drehzahl des rechten Motors.", 1400]
  };
  function lesson(f) {
    let name = "start";
    if (index === last) name = load.checked ? "end" : "plain";
    else if (!f.enabled) name = "coast";
    else if (!load.checked) name = "plain";
    else if (f.time_ms === 1200) name = "begin";
    else if (f.time_ms === 2400) name = "release";
    else if (f.load_right) name = "load";
    else if (f.time_ms > 2400) name = "recover";
    get("phase").textContent = index === last ? "Fahrtende" : lessons[name][0];
    if (name === currentNote) return;
    currentNote = name;
    const [, title, explanation, ms] = lessons[name];
    get("phase").dataset.phase = name;
    get("note-title").textContent = title;
    get("explain").textContent = explanation;
    if (name === "plain") {
      get("jump").textContent = "Mit Last vergleichen";
      get("jump").onclick = () => { pause(); load.checked = true; selectRun(); };
    } else {
      get("jump").textContent = "Zu " + number(ms / 1000, 2) + " s →";
      get("jump").onclick = () => seekTo(ms / period);
    }
  }
  function paint() {
    const f = run[index];
    seek.value = index;
    seek.setAttribute("aria-valuetext", f.time_ms + " Millisekunden");
    document.querySelector(".timeline").style.setProperty("--pos", 100 * index / last + "%");
    get("time").value = number(f.time_ms / 1000, 2);
    get("back").disabled = index === 0;
    get("next").disabled = index === last;
    get("reset").disabled = index === 0;
    for (const k of ["pi", "open"]) {
      const row = f[k];
      get(k + "-x").textContent = number(row.x_mm, 1);
      get(k + "-y").textContent = number(row.y_mm, 1);
      get(k + "-yaw").textContent = number(row.yaw_rad, 4);
      get(k + "-v").textContent = number(row.v_mps, 3);
      get(k + "-pwm").textContent = row.pwm[1];
    }
    get("age").textContent = f.age_ms + " ms";
    get("can").textContent = f.enabled ? "Freigegeben" : "Gesperrt";
    document.querySelector(".can").classList.toggle("blocked", !f.enabled);
    document.querySelector(".meter div").style.width = Math.min(100, f.age_ms / 250 * 100) + "%";
    lesson(f);
    moveCursor();
    map(run, index, visible);
  }
  function playing(on) {
    play.classList.toggle("playing", on);
    const label = on ? "Pause" : "Abspielen";
    play.setAttribute("aria-label", label);
    play.title = label + " (Leertaste)";
  }
  function pause() {
    cancelAnimationFrame(frame);
    frame = 0;
    playing(false);
  }
  function seekTo(n) {
    pause();
    index = Math.max(0, Math.min(last, Math.round(n)));
    paint();
  }
  function tick(now) {
    // Zeitbasis statt Bildzähler. Auch bei langsamer Anzeige bleibt die Versuchszeit korrekt.
    const next = Math.min(last, origin + Math.floor(Math.max(0, now - startTime) * tempo / period));
    if (next !== index) { index = next; paint(); }
    if (index >= last) pause();
    else frame = requestAnimationFrame(tick);
  }
  function start() {
    if (index === last) { index = 0; paint(); }
    origin = index;
    startTime = performance.now();
    playing(true);
    frame = requestAnimationFrame(tick);
  }
  function toggle() { if (frame) pause(); else start(); }
  play.onclick = toggle;
  get("back").onclick = () => seekTo(index - 1);
  get("next").onclick = () => seekTo(index + 1);
  get("reset").onclick = () => seekTo(0);
  seek.oninput = () => seekTo(seek.valueAsNumber);
  speed.onchange = () => {
    tempo = +speed.value;
    origin = index;
    startTime = performance.now();
  };
  document.querySelectorAll("[data-ms]").forEach(b => {
    b.onclick = () => seekTo(+b.dataset.ms / period);
  });
  function selectRun() {
    run = load.checked ? loaded : plain;
    document.querySelector(".timeline").classList.toggle("plain", !load.checked);
    drawChart();
    paint();
  }
  load.onchange = selectRun;
  for (const key of ["pi", "open"]) {
    get(key).onclick = () => {
      visible[key] = !visible[key];
      if (!visible.pi && !visible.open) visible[key === "pi" ? "open" : "pi"] = true;
      for (const k of ["pi", "open"]) get(k).setAttribute("aria-pressed", visible[k]);
      paint();
    };
  }
  function chartSeek(e) {
    const x = e.clientX - chart.getBoundingClientRect().left;
    seekTo((x - chartX(0)) / (chartX(last) - chartX(0)) * last);
  }
  chart.onpointerdown = e => { chart.setPointerCapture(e.pointerId); chartSeek(e); };
  chart.onpointermove = e => { if (chart.hasPointerCapture(e.pointerId)) chartSeek(e); };
  get("help").onclick = () => { pause(); guide.showModal(); };
  get("close").onclick = () => guide.close();
  document.addEventListener("visibilitychange", () => { if (document.hidden) pause(); });
  document.addEventListener("keydown", e => {
    if (guide.open || e.ctrlKey || e.metaKey || e.altKey || e.target.matches("input, select, textarea")) return;
    if (e.key === " " && !e.target.matches("button")) { if (!e.repeat) toggle(); }
    else if (e.key === "ArrowRight") seekTo(index + 1);
    else if (e.key === "ArrowLeft") seekTo(index - 1);
    else if (e.key === "Home") seekTo(0);
    else if (e.key === "End") seekTo(last);
    else return;
    e.preventDefault();
  });
  tempo = +speed.value;
  selectRun();
  new ResizeObserver(drawChart).observe(chart);
})();
