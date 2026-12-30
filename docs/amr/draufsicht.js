// ju -- 30-Dez-26 -- draufsicht.js
// Eine Welteinheit entspricht einem Millimeter. Im Kamerabild zeigt +x nach rechts, +y nach oben.
function createDriveView(field, data) {
  const canvas = field.querySelector("#scene");
  const grid = field.querySelector("#grid");
  const markers = field.querySelector("#markers");
  const points = field.querySelector("#points");
  let showPoints = false;
  const keys = ["pi", "open"];
  const colors = { pi: "#46c0ff", open: "#ffb451" };
  const zooms = [1, 1.4, 1.8, 2.2, 2.6];
  const minus = field.querySelector("#out");
  const plus = field.querySelector("#in");
  const ruler = field.querySelector("#scale");
  const tracks = [data.loaded, data.plain];
  const endX = Math.max(...tracks.flatMap(run => keys.map(k => run.at(-1)[k].x_mm)));
  let zoom = 0, cx = endX / 2, cy = -26, w, h, scale, drag;
  let run = data.loaded, index = run.length - 1, visible = { pi: true, open: true };
  const sx = x => w / 2 + (x - cx) * scale;
  const sy = y => h / 2 - (y - cy) * scale;
  const robotScale = () => Math.min(1.15, Math.max(.80, 2.45 / scale));

  // Gitter und Beschriftung benutzen denselben Ausschnitt wie die orthografische Kamera.
  function drawGrid() {
    const unit = scale < 1.25 ? 100 : scale >= 4 ? 25 : 50;
    const size = unit * scale;
    const x = sx(0), y = sy(0);
    const origin = x > 14 && y > 74 && y < h - 40 && !showPoints;
    const labels = [];
    for (let i = 1; i * unit <= endX; i++) {
      const px = sx(i * unit);
      if (px > 16 && px < w - 24 && y > 90 && y < h - 40 && !showPoints) {
        labels.push('<text x="' + px + '" y="' + (y - 23) + '">' + i * unit + '</text>');
      }
    }
    grid.innerHTML = `
      <defs>
        <pattern id="small" x="${x}" y="${y}" width="${size/5}" height="${size/5}" patternUnits="userSpaceOnUse">
          <path d="M0 ${size/5}V0H${size/5}" stroke="#99bbdb" stroke-opacity=".15"/>
        </pattern>
        <pattern id="large" x="${x - size/2}" y="${y - size/2}" width="${size}" height="${size}" patternUnits="userSpaceOnUse">
          <path d="M0 ${size/2}h${size}M${size/2} 0v${size}" stroke="#9cc5ed" stroke-opacity=".13"/>
          <path d="M${size/2 - 3} ${size/2}h6M${size/2} ${size/2 - 3}v6" stroke="#abd3f8" stroke-opacity=".34"/>
        </pattern>
      </defs>
      <rect width="100%" height="100%" fill="url(#small)"/>
      <rect width="100%" height="100%" fill="url(#large)"/>
      <path d="M0 ${y}H${w}" stroke="#adc6df" stroke-opacity=".66" stroke-dasharray="5 6"/>
      <g fill="#91a9c5" text-anchor="middle" font-family="monospace" font-size="11">${labels.join("")}</g>
      ${origin ? `<g transform="translate(${x} ${y})">
        <path d="M0 -40V40" stroke="#aac7e6" stroke-width="1.25"/>
        <circle r="8" fill="#192d47" stroke="#cedbea" stroke-width="2"/>
        <text y="-52" text-anchor="middle" fill="#c6d9ed" font-family="monospace" font-size="11">START</text>
      </g>` : ""}
      <g fill="#c0d0e3" font-size="11" font-family="monospace">
        <text x="${w-12}" y="${y-8}" text-anchor="end">+x</text>
      </g>`;
    const length = size > w * .26 ? unit / 2 : unit;
    ruler.textContent = length.toLocaleString("de-DE") + " mm";
    ruler.style.setProperty("--ruler", length * scale + "px");
  }

  function drawPoints() {
    if (!showPoints) return;
    markers.innerHTML = keys.map(key => {
      if (!visible[key]) return "";
      const pose = run[index][key];
      const x = sx(pose.x_mm), y = sy(pose.y_mm);
      if (x < 0 || x > w || y < 0 || y > h) return "";
      const labelX = Math.min(w - 67, Math.max(67, x));
      const labelY = key === "pi" ? Math.max(76, y - 42) : Math.min(h - 74, y + 42);
      const magnitude = Math.abs(pose.y_mm).toFixed(2);
      const value = (pose.y_mm < 0 && +magnitude ? "−" : "") + magnitude.replace(".", ",");
      const name = key === "pi" ? "PI" : "Vorst.";
      return `<g stroke="${colors[key]}">
          <path d="M${x} ${y}L${labelX} ${labelY}" stroke-width="1.5"/>
          <circle cx="${x}" cy="${y}" r="${key === "pi" ? 7 : 4}" fill="#13243a" stroke-width="2.5"/>
          <rect x="${labelX-63}" y="${labelY-14}" rx="7" width="126" height="28" fill="#102037"/>
          <text x="${labelX}" y="${labelY+4}" text-anchor="middle" stroke="none" fill="${colors[key]}"
                font-family="monospace" font-size="12">${name} ${value} mm</text>
        </g>`;
    }).join("");
  }

  // Verkleinertes Fahrzeugsymbol. Der Drehpunkt liegt genau in der Radachsenmitte.
  function robot(key) {
    const body = new THREE.Group();
    const coat = color => new THREE.MeshStandardMaterial({ color, roughness: .57, metalness: .18 });
    const lit = color => new THREE.MeshBasicMaterial({ color });
    const paint = coat(key === "pi" ? 0x159fee : 0xf59a23);
    const trim = lit(colors[key]), black = coat(0x101c29), rubber = coat(0x303f54);
    const alloy = coat(0xb7c9da), white = lit(0xf5fbff);
    function mesh(parent, geometry, material, x, y, z) {
      const part = new THREE.Mesh(geometry, material);
      part.position.set(x, y, z);
      parent.add(part);
      return part;
    }
    function box(mat, x, y, z, length, width, height, radius = .5) {
      return mesh(body, new THREE.RoundedBoxGeometry(length, width, height, 2, radius), mat, x, y, z);
    }
    function disk(mat, x, y, z, radius, height) {
      const part = mesh(body, new THREE.CylinderGeometry(radius, radius, height, 32), mat, x, y, z);
      part.rotation.x = Math.PI / 2;
    }
    box(black, 0, 0, 3, 43, 23, 6, 3);
    box(alloy, 0, 0, 6, 40, 23, 3, 1.5);
    box(paint, 0, 0, 8, 39, 22, 4, 2);
    box(trim, 2, 0, 10, 25, 19, .8);
    box(paint, 2, 0, 10.5, 23, 17, 1);
    // Laserscanner, Lüftung, Frontpfeil und seitliche Positionsleuchten.
    disk(black, -6.8, 0, 11, 6.7, 1.8);
    disk(alloy, -6.8, 0, 12, 5.3, 1.5);
    disk(black, -6.8, 0, 13, 4.4, 1);
    disk(trim, -6.8, 0, 13.6, 1.5, .5);
    for (let i = -2; i <= 2; i++) box(black, -16.3, i * 2.2, 10, 2.7, 1, 1);
    box(black, 19.2, 0, 9.5, 2.3, 12, 2);
    const wheels = [1, -1].map(side => {
      box(white, 18.4, side * 7.7, 10, 2.6, 3.8, 1.5);
      box(white, 6.7, side * 2.65, 11.6, 8.7, 2.7, 1.1).rotation.z = -side * .78;
      box(black, 0, side * 11.4, 4.5, 16, 3, 4);
      const wheel = new THREE.Group();
      wheel.position.set(0, side * 14.5, 6.3);
      body.add(wheel);
      mesh(wheel, new THREE.CylinderGeometry(6.1, 6.1, 5.9, 24), black, 0, 0, 0);
      const tread = new THREE.BoxGeometry(1.25, 5.7, .7);
      for (let i = 0; i < 16; i++) {
        const a = i * Math.PI / 8;
        mesh(wheel, tread, rubber, 6.1 * Math.sin(a), 0, 6.1 * Math.cos(a)).rotation.y = a;
      }
      return wheel;
    });
    return { body, wheels };
  }

  function webgl(context) {
    const renderer = new THREE.WebGLRenderer({ canvas, context, alpha: true, antialias: true });
    const scene = new THREE.Scene();
    const camera = new THREE.OrthographicCamera(-1, 1, 1, -1, .1, 300);
    const light = new THREE.DirectionalLight(0xfff9f2, 2.45);
    light.position.set(-20, 45, 70);
    scene.add(light, new THREE.HemisphereLight(0xffffff, 0xb7cce5, 1.85));
    const vehicles = {};
    for (const key of keys) {
      const model = robot(key);
      scene.add(model.body);
      const dashed = key === "open";
      model.trails = tracks.map(rows => {
        const geometry = new THREE.LineGeometry();
        geometry.setPositions(rows.flatMap(r => [r[key].x_mm, r[key].y_mm, dashed ? .4 : 0]));
        const material = new THREE.LineMaterial({
          color: colors[key], dashed, dashSize: 10, gapSize: 7, linewidth: dashed ? 3.5 : 4
        });
        const line = new THREE.Line2(geometry, material);
        line.computeLineDistances();
        scene.add(line);
        return line;
      });
      vehicles[key] = model;
    }
    canvas.addEventListener("webglcontextrestored", () => refresh());
    return {
      resize() {
        const ratio = Math.min(window.devicePixelRatio || 1, 2);
        if (renderer.getPixelRatio() !== ratio) renderer.setPixelRatio(ratio);
        if (canvas.width !== Math.floor(w * ratio) || canvas.height !== Math.floor(h * ratio))
          renderer.setSize(w, h, false);
        camera.left = -w / (2 * scale);
        camera.right = -camera.left;
        camera.top = h / (2 * scale);
        camera.bottom = -camera.top;
        camera.position.set(cx, cy, 150);
        camera.updateProjectionMatrix();
      },
      paint() {
        for (const key of keys) {
          const { body, wheels, trails } = vehicles[key];
          const v = run[index][key];
          trails.forEach((line, i) => {
            line.visible = visible[key] && tracks[i] === run && index > 0;
            line.geometry.instanceCount = index;
            line.material.dashScale = scale;
          });
          body.visible = visible[key] && !showPoints;
          body.scale.setScalar(robotScale());
          // Zwei diskrete Höhen verhindern Flimmern beim Überlagern am Start.
          body.position.set(v.x_mm, v.y_mm, key === "pi" ? 55 : 3);
          body.rotation.z = v.yaw_rad;
          wheels.forEach((wheel, i) => {
            wheel.rotation.y = 2 * Math.PI * v.ticks[i] / data.ticks_per_rev[i];
          });
        }
        renderer.render(scene, camera);
      }
    };
  }

  // Auch ohne WebGL bleiben die Zeitsteuerung und beide nativen Fahrspuren nutzbar.
  function flat() {
    document.getElementById("engine").textContent = "2D-Ersatzansicht · WebGL 2 nicht verfügbar";
    const ctx = canvas.getContext("2d");
    return {
      resize() { canvas.width = w * 2; canvas.height = h * 2; ctx.scale(2, 2); },
      paint() {
        ctx.clearRect(0, 0, w, h);
        for (const key of keys) {
          if (!visible[key]) continue;
          ctx.strokeStyle = colors[key];
          ctx.lineWidth = 3;
          ctx.setLineDash(key === "pi" ? [] : [10, 7]);
          ctx.beginPath();
          for (let i = 0; i <= index; i++) ctx.lineTo(sx(run[i][key].x_mm), sy(run[i][key].y_mm));
          ctx.stroke();
        }
        if (showPoints) return;
        for (const key of ["open", "pi"]) {
          if (!visible[key]) continue;
          const v = run[index][key];
          ctx.save();
          ctx.translate(sx(v.x_mm), sy(v.y_mm));
          ctx.rotate(-v.yaw_rad);
          ctx.scale(scale * robotScale(), scale * robotScale());
          ctx.fillStyle = "#0e1929";
          ctx.fillRect(-7, -17, 14, 34);
          ctx.fillStyle = colors[key];
          ctx.beginPath();
          ctx.roundRect(-20, -12, 40, 24, 4);
          ctx.fill();
          ctx.fillStyle = "#112239";
          ctx.beginPath();
          ctx.arc(-7, 0, 6, 0, Math.PI * 2);
          ctx.fill();
          ctx.setLineDash([]);
          ctx.strokeStyle = "#fff";
          ctx.beginPath();
          ctx.moveTo(5, -6); ctx.lineTo(11, 0); ctx.lineTo(5, 6); ctx.stroke();
          ctx.restore();
        }
      }
    };
  }

  const context = window.THREE && canvas.getContext("webgl2", { alpha: true, antialias: true });
  const scene = context ? webgl(context) : flat();
  function centerOnVehicles() {
    const poses = keys.filter(k => visible[k]).map(k => run[index][k]);
    cx = poses.reduce((sum, p) => sum + p.x_mm, 0) / poses.length;
    cy = poses.reduce((sum, p) => sum + p.y_mm, 0) / poses.length;
  }
  function refresh() {
    w = field.clientWidth;
    h = field.clientHeight;
    if (!w || !h) return;
    scale = Math.min(w / (endX + 84), (h - 126) / 110) * zooms[zoom];
    minus.disabled = zoom === 0;
    plus.disabled = zoom === zooms.length - 1;
    field.classList.toggle("zoomed", zoom > 0);
    if (!zoom) { cx = endX / 2; cy = -26; }
    cx = Math.max(0, Math.min(endX, cx));
    cy = Math.max(-65, Math.min(10, cy));
    drawGrid();
    scene.resize();
    scene.paint();
    drawPoints();
  }
  points.onclick = () => {
    showPoints = !showPoints;
    points.setAttribute("aria-pressed", showPoints);
    points.title = showPoints ? "Fahrzeuge anzeigen" : "Versatz der Achsmitten anzeigen";
    markers.replaceChildren();
    refresh();
  };
  minus.onclick = () => { zoom--; centerOnVehicles(); refresh(); };
  plus.onclick = () => { zoom++; centerOnVehicles(); refresh(); };
  field.querySelector("#fit").onclick = () => { zoom = 0; refresh(); };
  canvas.onpointerdown = e => {
    if (!zoom || drag) return;
    drag = { id: e.pointerId, x: e.clientX, y: e.clientY, cx, cy };
    canvas.setPointerCapture(e.pointerId);
  };
  canvas.onpointermove = e => {
    if (drag?.id !== e.pointerId) return;
    cx = drag.cx - (e.clientX - drag.x) / scale;
    cy = drag.cy + (e.clientY - drag.y) / scale;
    refresh();
  };
  canvas.onlostpointercapture = e => { if (drag?.id === e.pointerId) drag = null; };
  new ResizeObserver(refresh).observe(field);
  refresh();
  field.dataset.renderer = context ? "three" : "2d";
  return (rows, step, show) => {
    run = rows;
    index = step;
    visible = show;
    // Beim Spulen und Abspielen im Zoom den sichtbaren Achsmitten folgen.
    if (zoom && !drag) {
      centerOnVehicles();
      refresh();
      return;
    }
    scene.paint();
    drawPoints();
  };
}
