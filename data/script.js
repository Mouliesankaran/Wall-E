(() => {
  "use strict";

  const $ = (id) => document.getElementById(id);

  const VALID_PAGES = ["control", "servos", "eyes"];
  const VALID_EMOTIONS = ["normal", "happy", "sad", "excited", "sleep", "hello", "bye", "thinking"];

  const state = {
    ws: null,
    connected: false,
    reconnectTimer: null,
    heartbeatTimer: null,
    driveSpeed: 75,
    currentPage: "control",
    emotion: "normal",
    calInitialized: false,
    cal: {
      head: { min: 0, max: 180, home: 90 },
      left_hand: { min: 0, max: 180, home: 90 },
      right_hand: { min: 0, max: 180, home: 90 },
    },
  };

  function log(msg) {
    const out = $("logOutput");
    const ts = new Date().toLocaleTimeString();
    const line = document.createElement("div");
    line.textContent = `[${ts}] ${msg}`;
    out.appendChild(line);
    out.scrollTop = out.scrollHeight;
  }

  // --- Page Navigation (keeps single persistent WebSocket alive) ---
  function showPage(pageName, updateHash = true) {
    const target = VALID_PAGES.includes(pageName) ? pageName : "control";
    if (state.currentPage === "control" && target !== "control" && activeKey) {
      activeKey = null;
      stopDrive();
    }
    state.currentPage = target;

    document.querySelectorAll(".page").forEach((el) => {
      const match = el.id === `page-${target}`;
      el.hidden = !match;
      el.classList.toggle("active", match);
    });

    document.querySelectorAll(".nav-tab").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.page === target);
    });

    if (updateHash && window.location.hash !== `#${target}`) {
      history.replaceState(null, "", `#${target}`);
    }
  }

  document.querySelectorAll(".nav-tab").forEach((btn) => {
    btn.addEventListener("click", () => showPage(btn.dataset.page));
  });

  window.addEventListener("hashchange", () => {
    const hashPage = window.location.hash.replace("#", "");
    if (VALID_PAGES.includes(hashPage)) {
      showPage(hashPage, false);
    }
  });

  // --- Connection & Telemetry ---
  function getDefaultHost() {
    if (window.location.protocol === "file:" || !window.location.host) {
      return "192.168.4.1";
    }
    return window.location.host;
  }

  function setConnStatus(status) {
    const dot = $("connDot");
    const text = $("connText");
    dot.className = "dot";
    if (status === "connected") {
      dot.classList.add("connected");
      text.textContent = "Connected";
      state.connected = true;
    } else if (status === "connecting") {
      dot.classList.add("connecting");
      text.textContent = "Connecting...";
      state.connected = false;
    } else {
      text.textContent = "Disconnected";
      state.connected = false;
    }
  }

  function sendCmd(payload) {
    const json = JSON.stringify(payload);
    if (state.ws && state.ws.readyState === WebSocket.OPEN) {
      state.ws.send(json);
    } else {
      log(`Offline preview: ${json}`);
    }
  }

  function connectWS() {
    const host = ($("hostInput").value || getDefaultHost()).trim();
    $("hostInput").value = host;

    if (state.ws) {
      state.ws.onclose = null;
      state.ws.close();
    }
    clearTimeout(state.reconnectTimer);
    clearInterval(state.heartbeatTimer);

    const proto = window.location.protocol === "https:" ? "wss" : "ws";
    const url = `${proto}://${host}/ws`;
    setConnStatus("connecting");
    log(`Connecting to ${url}...`);

    try {
      state.ws = new WebSocket(url);
    } catch (err) {
      setConnStatus("disconnected");
      log(`WebSocket error: ${err.message}`);
      return;
    }

    state.ws.onopen = () => {
      setConnStatus("connected");
      log("WebSocket connected.");
      sendCmd({ cmd: "cal_get" });
      state.heartbeatTimer = setInterval(() => {
        if (state.ws && state.ws.readyState === WebSocket.OPEN) {
          state.ws.send(JSON.stringify({ cmd: "ping" }));
        }
      }, 1000);
    };

    state.ws.onmessage = (evt) => {
      try {
        const data = JSON.parse(evt.data);
        handleTelemetry(data);
      } catch {
        log(`RX: ${evt.data}`);
      }
    };

    state.ws.onclose = () => {
      clearInterval(state.heartbeatTimer);
      setConnStatus("disconnected");
      log("Disconnected. Retrying in 3s...");
      state.reconnectTimer = setTimeout(connectWS, 3000);
    };

    state.ws.onerror = () => {
      setConnStatus("disconnected");
    };
  }

  function syncEmotionUI(emotionName) {
    const expr = VALID_EMOTIONS.includes(emotionName) ? emotionName : "normal";
    state.emotion = expr;

    document.querySelectorAll(".btn-emotion").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.emotion === expr);
    });

    const screen = $("oledScreen");
    if (screen) {
      screen.className = `oled-screen expr-${expr}`;
    }
    const label = $("activeEmotionLabel");
    if (label) {
      label.textContent = expr.charAt(0).toUpperCase() + expr.slice(1);
    }
  }

  function syncBodyServoSlidersToHome() {
    const map = [
      ["headSlider", "headVal", "head"],
      ["leftHandSlider", "leftHandVal", "left_hand"],
      ["rightHandSlider", "rightHandVal", "right_hand"],
    ];
    map.forEach(([sliderId, labelId, key]) => {
      const home = state.cal[key].home;
      $(sliderId).value = home;
      $(labelId).textContent = `${home}°`;
    });
  }

  function handleTelemetry(data) {
    if (typeof data.distance === "number") {
      const d = data.distance;
      $("distVal").textContent = d > 0 ? `${d.toFixed(1)} cm` : "-- cm";
      const pct = d > 0 ? Math.min(100, Math.max(0, (d / 100) * 100)) : 0;
      const bar = $("distBar");
      bar.style.width = `${pct}%`;
      const thresh = Number($("obsThreshold").value);
      const blocked = d > 0 && d <= thresh;
      bar.style.background = blocked ? "var(--danger)" : "var(--ok)";
      $("obsState").textContent = blocked ? "BLOCKED" : "Clear";
      $("obsState").className = blocked ? "metric-value alert" : "metric-value";
    }

    if (typeof data.avoid === "boolean") {
      $("avoidToggle").checked = data.avoid;
      $("modeVal").textContent = data.avoid ? "Auto Avoid" : "Manual";
    }

    if (typeof data.threshold === "number") {
      $("obsThreshold").value = data.threshold;
      $("obsThresholdVal").textContent = `${data.threshold} cm`;
    }

    if (typeof data.leftWheel === "number" && typeof data.rightWheel === "number") {
      $("wheelVal").textContent = `${data.leftWheel}% / ${data.rightWheel}%`;
    }

    if (typeof data.emotion === "string" && data.emotion !== state.emotion) {
      syncEmotionUI(data.emotion);
    }

    if (data.cal) {
      Object.keys(data.cal).forEach((k) => {
        if (state.cal[k]) state.cal[k] = data.cal[k];
      });
      refreshCalUI(!state.calInitialized);
      if (!state.calInitialized) {
        syncBodyServoSlidersToHome();
        state.calInitialized = true;
      }
    }
  }

  // --- Wheel Output & Joystick Control ---
  function updateWheelUI(left, right) {
    $("leftWheel").value = left;
    $("rightWheel").value = right;
    $("leftWheelVal").textContent = `${left}%`;
    $("rightWheelVal").textContent = `${right}%`;
    $("wheelVal").textContent = `${left}% / ${right}%`;
    $("joyVectorVal").textContent = `${left}%, ${right}%`;
  }

  function driveDirection(dir) {
    const s = state.driveSpeed;
    let l = 0;
    let r = 0;
    if (dir === "forward") { l = s; r = s; }
    else if (dir === "backward") { l = -s; r = -s; }
    else if (dir === "left") { l = -s; r = s; }
    else if (dir === "right") { l = s; r = -s; }

    updateWheelUI(l, r);
    sendCmd({ cmd: "drive", left: l, right: r });
  }

  function stopDrive() {
    resetJoystickVisual();
    updateWheelUI(0, 0);
    sendCmd({ cmd: "stop" });
  }

  const joyState = {
    active: false,
    pointerId: null,
    lastSentMs: 0,
    lastL: 0,
    lastR: 0,
  };

  function resetJoystickVisual() {
    const pad = $("joystickPad");
    const knob = $("joystickKnob");
    pad.classList.remove("dragging");
    knob.style.transform = "translate(0px, 0px)";
    joyState.active = false;
    joyState.pointerId = null;
    joyState.lastL = 0;
    joyState.lastR = 0;
  }

  function handleJoystickMove(clientX, clientY) {
    const pad = $("joystickPad");
    const knob = $("joystickKnob");
    const rect = pad.getBoundingClientRect();
    const cx = rect.left + rect.width / 2;
    const cy = rect.top + rect.height / 2;
    const maxR = Math.max(20, rect.width / 2 - knob.offsetWidth / 2 - 6);

    let dx = clientX - cx;
    let dy = clientY - cy;
    const dist = Math.hypot(dx, dy);
    if (dist > maxR) {
      const scale = maxR / dist;
      dx *= scale;
      dy *= scale;
    }

    knob.style.transform = `translate(${dx.toFixed(1)}px, ${dy.toFixed(1)}px)`;

    const nx = dx / maxR;
    const ny = -dy / maxR;

    let left = 0;
    let right = 0;
    if (Math.hypot(nx, ny) >= 0.08) {
      const rawL = ny + nx;
      const rawR = ny - nx;
      const mag = Math.max(1, Math.abs(rawL), Math.abs(rawR));
      left = Math.round((rawL / mag) * state.driveSpeed);
      right = Math.round((rawR / mag) * state.driveSpeed);
    }

    updateWheelUI(left, right);

    const now = performance.now();
    const changed = left !== joyState.lastL || right !== joyState.lastR;
    const crossingZero = (left === 0 && right === 0) !== (joyState.lastL === 0 && joyState.lastR === 0);
    if (changed && (crossingZero || now - joyState.lastSentMs >= 60)) {
      joyState.lastL = left;
      joyState.lastR = right;
      joyState.lastSentMs = now;
      if (left === 0 && right === 0) {
        sendCmd({ cmd: "stop" });
      } else {
        sendCmd({ cmd: "drive", left, right });
      }
    }
  }

  const joystickPad = $("joystickPad");
  joystickPad.addEventListener("pointerdown", (e) => {
    e.preventDefault();
    joyState.active = true;
    joyState.pointerId = e.pointerId;
    joystickPad.classList.add("dragging");
    joystickPad.setPointerCapture(e.pointerId);
    handleJoystickMove(e.clientX, e.clientY);
  });

  joystickPad.addEventListener("pointermove", (e) => {
    if (!joyState.active || e.pointerId !== joyState.pointerId) return;
    e.preventDefault();
    handleJoystickMove(e.clientX, e.clientY);
  });

  const endJoystick = (e) => {
    if (!joyState.active || e.pointerId !== joyState.pointerId) return;
    e.preventDefault();
    if (joystickPad.hasPointerCapture(e.pointerId)) {
      joystickPad.releasePointerCapture(e.pointerId);
    }
    stopDrive();
  };

  joystickPad.addEventListener("pointerup", endJoystick);
  joystickPad.addEventListener("pointercancel", endJoystick);

  // Optional Precision D-Pad
  document.querySelectorAll(".dpad-btn[data-dir]").forEach((btn) => {
    const dir = btn.dataset.dir;
    const start = (e) => {
      e.preventDefault();
      btn.classList.add("active");
      driveDirection(dir);
    };
    const end = (e) => {
      e.preventDefault();
      btn.classList.remove("active");
      stopDrive();
    };
    btn.addEventListener("pointerdown", start);
    btn.addEventListener("pointerup", end);
    btn.addEventListener("pointercancel", end);
    btn.addEventListener("pointerleave", () => {
      if (btn.classList.contains("active")) {
        btn.classList.remove("active");
        stopDrive();
      }
    });
  });

  $("stopBtn").addEventListener("click", stopDrive);
  $("dpadStopBtn").addEventListener("click", stopDrive);
  $("zeroWheelsBtn").addEventListener("click", stopDrive);
  $("estopBtn").addEventListener("click", () => {
    stopDrive();
    sendCmd({ cmd: "estop" });
    log("EMERGENCY STOP triggered.");
  });

  $("driveSpeed").addEventListener("input", (e) => {
    state.driveSpeed = Number(e.target.value);
    $("driveSpeedVal").textContent = `${state.driveSpeed}%`;
  });

  function sendIndependentWheels() {
    const l = Number($("leftWheel").value);
    const r = Number($("rightWheel").value);
    updateWheelUI(l, r);
    sendCmd({ cmd: "drive", left: l, right: r });
  }

  $("leftWheel").addEventListener("input", sendIndependentWheels);
  $("rightWheel").addEventListener("input", sendIndependentWheels);

  // --- Body Servos ---
  [
    ["headSlider", "headVal"],
    ["leftHandSlider", "leftHandVal"],
    ["rightHandSlider", "rightHandVal"],
  ].forEach(([sliderId, labelId]) => {
    const el = $(sliderId);
    el.addEventListener("input", () => {
      const angle = Number(el.value);
      $(labelId).textContent = `${angle}°`;
      sendCmd({ cmd: "servo", target: el.dataset.servo, angle });
    });
  });

  $("homeServosBtn").addEventListener("click", () => {
    ["head", "left_hand", "right_hand"].forEach((t) => {
      const home = state.cal[t].home;
      sendCmd({ cmd: "servo", target: t, angle: home });
    });
    syncBodyServoSlidersToHome();
  });

  // --- Obstacle Avoidance ---
  function sendAvoidConfig() {
    const enabled = $("avoidToggle").checked;
    const distance = Number($("obsThreshold").value);
    $("modeVal").textContent = enabled ? "Auto Avoid" : "Manual";
    sendCmd({ cmd: "avoid", enabled, distance });
  }

  $("avoidToggle").addEventListener("change", sendAvoidConfig);
  $("obsThreshold").addEventListener("input", (e) => {
    $("obsThresholdVal").textContent = `${e.target.value} cm`;
  });
  $("obsThreshold").addEventListener("change", sendAvoidConfig);

  // --- Servo Calibration ---
  function currentCalServo() {
    return $("calServoSelect").value;
  }

  function refreshCalUI(resetTestSlider = false) {
    const key = currentCalServo();
    const c = state.cal[key];
    $("calMinVal").textContent = `${c.min}°`;
    $("calHomeVal").textContent = `${c.home}°`;
    $("calMaxVal").textContent = `${c.max}°`;
    if (resetTestSlider) {
      $("calTestSlider").value = c.home;
      $("calTestVal").textContent = `${c.home}°`;
    }
  }

  $("calServoSelect").addEventListener("change", () => refreshCalUI(true));

  $("calTestSlider").addEventListener("input", (e) => {
    const angle = Number(e.target.value);
    $("calTestVal").textContent = `${angle}°`;
    sendCmd({ cmd: "cal_test", target: currentCalServo(), angle });
  });

  $("setMinBtn").addEventListener("click", () => {
    const key = currentCalServo();
    const val = Number($("calTestSlider").value);
    if (val >= state.cal[key].max) {
      log("Error: Min angle must be less than Max angle.");
      return;
    }
    state.cal[key].min = val;
    refreshCalUI(false);
    sendCmd({ cmd: "cal_set", target: key, ...state.cal[key] });
  });

  $("setMaxBtn").addEventListener("click", () => {
    const key = currentCalServo();
    const val = Number($("calTestSlider").value);
    if (val <= state.cal[key].min) {
      log("Error: Max angle must be greater than Min angle.");
      return;
    }
    state.cal[key].max = val;
    refreshCalUI(false);
    sendCmd({ cmd: "cal_set", target: key, ...state.cal[key] });
  });

  $("setHomeBtn").addEventListener("click", () => {
    const key = currentCalServo();
    const val = Number($("calTestSlider").value);
    if (val < state.cal[key].min || val > state.cal[key].max) {
      log("Error: Home angle must be between Min and Max.");
      return;
    }
    state.cal[key].home = val;
    refreshCalUI(false);
    sendCmd({ cmd: "cal_set", target: key, ...state.cal[key] });
  });

  $("saveCalBtn").addEventListener("click", () => {
    sendCmd({ cmd: "cal_save" });
    log("Requested NVS calibration save.");
  });

  $("resetCalBtn").addEventListener("click", () => {
    const key = currentCalServo();
    state.cal[key] = { min: 0, max: 180, home: 90 };
    refreshCalUI(true);
    sendCmd({ cmd: "cal_set", target: key, ...state.cal[key] });
    sendCmd({ cmd: "cal_test", target: key, angle: 90 });
  });

  // --- Emotions ---
  document.querySelectorAll(".btn-emotion").forEach((btn) => {
    btn.addEventListener("click", () => {
      const expr = btn.dataset.emotion;
      syncEmotionUI(expr);
      sendCmd({ cmd: "emotion", state: expr });
    });
  });

  // --- Keyboard Support (Desktop) ---
  const keyMap = {
    w: "forward",
    arrowup: "forward",
    s: "backward",
    arrowdown: "backward",
    a: "left",
    arrowleft: "left",
    d: "right",
    arrowright: "right",
  };
  let activeKey = null;

  function isTextInputFocused() {
    const el = document.activeElement;
    if (!el) return false;
    if (el.tagName === "TEXTAREA" || el.tagName === "SELECT") return true;
    return el.tagName === "INPUT" && el.type !== "range" && el.type !== "checkbox";
  }

  window.addEventListener("keydown", (e) => {
    if (isTextInputFocused()) return;

    if (e.code === "Space") {
      e.preventDefault();
      activeKey = null;
      stopDrive();
      sendCmd({ cmd: "estop" });
      log("EMERGENCY STOP triggered (Space).");
      return;
    }

    if (state.currentPage !== "control") return;
    if (document.activeElement && document.activeElement.tagName === "INPUT" && document.activeElement.type === "range" && e.key.startsWith("Arrow")) {
      return;
    }

    const normKey = e.key.toLowerCase();
    const dir = keyMap[normKey];
    if (dir) {
      if (e.key.startsWith("Arrow")) e.preventDefault();
      if (activeKey !== normKey) {
        activeKey = normKey;
        driveDirection(dir);
      }
    }
  });

  window.addEventListener("keyup", (e) => {
    const normKey = e.key.toLowerCase();
    if (keyMap[normKey] && activeKey === normKey) {
      activeKey = null;
      stopDrive();
    }
  });

  window.addEventListener("blur", () => {
    if (joyState.active || activeKey) {
      activeKey = null;
      stopDrive();
    }
  });

  // --- Init ---
  $("connectBtn").addEventListener("click", connectWS);
  $("clearLogBtn").addEventListener("click", () => { $("logOutput").innerHTML = ""; });
  $("hostInput").value = getDefaultHost();

  const initialPage = window.location.hash.replace("#", "");
  showPage(VALID_PAGES.includes(initialPage) ? initialPage : "control", false);
  refreshCalUI(true);
  syncEmotionUI("normal");
  log("WALL-E Control Deck ready.");
  if (window.location.protocol !== "file:") {
    connectWS();
  }
})();
