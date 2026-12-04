(() => {
  "use strict";

  const $ = (id) => document.getElementById(id);

  const state = {
    ws: null,
    connected: false,
    reconnectTimer: null,
    heartbeatTimer: null,
    driveSpeed: 75,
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

  function handleTelemetry(data) {
    if (typeof data.distance === "number") {
      const d = data.distance;
      $("distVal").textContent = d > 0 ? `${d.toFixed(1)} cm` : "-- cm";
      const pct = Math.min(100, Math.max(0, (d / 100) * 100));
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

    if (data.cal) {
      Object.keys(data.cal).forEach((k) => {
        if (state.cal[k]) state.cal[k] = data.cal[k];
      });
      refreshCalUI();
    }
  }

  // --- Drive Controls ---
  function driveDirection(dir) {
    const s = state.driveSpeed;
    let l = 0;
    let r = 0;
    if (dir === "forward") { l = s; r = s; }
    else if (dir === "backward") { l = -s; r = -s; }
    else if (dir === "left") { l = -s; r = s; }
    else if (dir === "right") { l = s; r = -s; }

    $("leftWheel").value = l;
    $("rightWheel").value = r;
    $("leftWheelVal").textContent = `${l}%`;
    $("rightWheelVal").textContent = `${r}%`;
    $("wheelVal").textContent = `${l}% / ${r}%`;
    sendCmd({ cmd: "drive", left: l, right: r });
  }

  function stopDrive() {
    $("leftWheel").value = 0;
    $("rightWheel").value = 0;
    $("leftWheelVal").textContent = "0%";
    $("rightWheelVal").textContent = "0%";
    $("wheelVal").textContent = "0% / 0%";
    sendCmd({ cmd: "stop" });
  }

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
    $("leftWheelVal").textContent = `${l}%`;
    $("rightWheelVal").textContent = `${r}%`;
    $("wheelVal").textContent = `${l}% / ${r}%`;
    sendCmd({ cmd: "drive", left: l, right: r });
  }

  $("leftWheel").addEventListener("input", sendIndependentWheels);
  $("rightWheel").addEventListener("input", sendIndependentWheels);
  $("zeroWheelsBtn").addEventListener("click", stopDrive);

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
    $("headSlider").value = state.cal.head.home;
    $("headVal").textContent = `${state.cal.head.home}°`;
    $("leftHandSlider").value = state.cal.left_hand.home;
    $("leftHandVal").textContent = `${state.cal.left_hand.home}°`;
    $("rightHandSlider").value = state.cal.right_hand.home;
    $("rightHandVal").textContent = `${state.cal.right_hand.home}°`;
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

  function refreshCalUI() {
    const key = currentCalServo();
    const c = state.cal[key];
    $("calMinVal").textContent = `${c.min}°`;
    $("calHomeVal").textContent = `${c.home}°`;
    $("calMaxVal").textContent = `${c.max}°`;
    $("calTestSlider").value = c.home;
    $("calTestVal").textContent = `${c.home}°`;
  }

  $("calServoSelect").addEventListener("change", refreshCalUI);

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
    refreshCalUI();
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
    refreshCalUI();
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
    refreshCalUI();
    sendCmd({ cmd: "cal_set", target: key, ...state.cal[key] });
  });

  $("saveCalBtn").addEventListener("click", () => {
    sendCmd({ cmd: "cal_save" });
    log("Requested NVS calibration save.");
  });

  $("resetCalBtn").addEventListener("click", () => {
    const key = currentCalServo();
    state.cal[key] = { min: 0, max: 180, home: 90 };
    refreshCalUI();
    sendCmd({ cmd: "cal_set", target: key, ...state.cal[key] });
  });

  // --- Emotions ---
  document.querySelectorAll(".btn-emotion").forEach((btn) => {
    btn.addEventListener("click", () => {
      document.querySelectorAll(".btn-emotion").forEach((b) => b.classList.remove("active"));
      btn.classList.add("active");
      sendCmd({ cmd: "emotion", state: btn.dataset.emotion });
    });
  });

  // --- Keyboard Support (Desktop) ---
  const keyMap = { w: "forward", ArrowUp: "forward", s: "backward", ArrowDown: "backward", a: "left", ArrowLeft: "left", d: "right", ArrowRight: "right" };
  let activeKey = null;

  window.addEventListener("keydown", (e) => {
    if (document.activeElement.tagName === "INPUT") return;
    if (e.code === "Space") {
      e.preventDefault();
      stopDrive();
      sendCmd({ cmd: "estop" });
      return;
    }
    const dir = keyMap[e.key];
    if (dir && activeKey !== e.key) {
      activeKey = e.key;
      driveDirection(dir);
    }
  });

  window.addEventListener("keyup", (e) => {
    if (keyMap[e.key] && activeKey === e.key) {
      activeKey = null;
      stopDrive();
    }
  });

  // --- Init ---
  $("connectBtn").addEventListener("click", connectWS);
  $("clearLogBtn").addEventListener("click", () => { $("logOutput").innerHTML = ""; });
  $("hostInput").value = getDefaultHost();
  refreshCalUI();
  log("WALL-E Control Deck ready.");
  if (window.location.protocol !== "file:") {
    connectWS();
  }
})();
