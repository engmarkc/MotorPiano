const KEY_TO_NOTE = new Map([
  // C4..B4
  ['a', 11], ['s', 12], ['d', 13], ['f', 14], ['g', 15], ['h', 16], ['j', 17],
  // C5..B5
  ['q', 21], ['w', 22], ['e', 23], ['r', 24], ['t', 25], ['y', 26], ['u', 27],
  // C3..B3
  ['z', 1], ['x', 2], ['c', 3], ['v', 4], ['b', 5], ['n', 6], ['m', 7],
]);

const NOTE_ORDER = [
  { key: 'z', note: 1,  label: 'C3\n(z)' },
  { key: 'x', note: 2,  label: 'D3\n(x)' },
  { key: 'c', note: 3,  label: 'E3\n(c)' },
  { key: 'v', note: 4,  label: 'F3\n(v)' },
  { key: 'b', note: 5,  label: 'G3\n(b)' },
  { key: 'n', note: 6,  label: 'A3\n(n)' },
  { key: 'm', note: 7,  label: 'B3\n(m)' },

  { key: 'a', note: 11, label: 'C4\n(a)' },
  { key: 's', note: 12, label: 'D4\n(s)' },
  { key: 'd', note: 13, label: 'E4\n(d)' },
  { key: 'f', note: 14, label: 'F4\n(f)' },
  { key: 'g', note: 15, label: 'G4\n(g)' },
  { key: 'h', note: 16, label: 'A4\n(h)' },
  { key: 'j', note: 17, label: 'B4\n(j)' },

  { key: 'q', note: 21, label: 'C5\n(q)' },
  { key: 'w', note: 22, label: 'D5\n(w)' },
  { key: 'e', note: 23, label: 'E5\n(e)' },
  { key: 'r', note: 24, label: 'F5\n(r)' },
  { key: 't', note: 25, label: 'G5\n(t)' },
  { key: 'y', note: 26, label: 'A5\n(y)' },
  { key: 'u', note: 27, label: 'B5\n(u)' },
];

const JIANPU_BASE = new Map([
  ['1', 11], ['2', 12], ['3', 13], ['4', 14], ['5', 15], ['6', 16], ['7', 17],
]);

const JIANPU_PRESETS = [
  {
    name: '小星星',
    text: '1 1 5 5 6 6 5- | 4 4 3 3 2 2 1- | 5 5 4 4 3 3 2- | 5 5 4 4 3 3 2- | 1 1 5 5 6 6 5- | 4 4 3 3 2 2 1-'
  },
  {
    name: '两只老虎',
    text: '1 2 3 1 | 1 2 3 1 | 3 4 5- | 3 4 5- | 5 6 5 4 3 1 | 5 6 5 4 3 1 | 1 5 1- | 1 5 1-'
  },
  {
    name: '生日快乐',
    text: "5 5 6 5 1' 7- | 5 5 6 5 2' 1'- | 5 5 5' 3' 1' 7 6- | 4' 4' 3' 1' 2' 1'-"
  },
  {
    name: '世上只有妈妈好',
    text: "6. 5 3 5 | 1' 6 5 6 - | 3 5 6 5 3 | 1 6. 5 3 2 - |2. 3 5 5 6 | 3 2 1 - | 5. 3 2 1 6. 1 | 5. - - - |"
  }
];

const FIXED_BAUD = 115200;

function nowTs() {
  const d = new Date();
  const pad = (n) => String(n).padStart(2, '0');
  return `${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
}

function clampNumber(value, min, max) {
  if (!Number.isFinite(value)) return min;
  return Math.max(min, Math.min(max, value));
}

function buildFrame(cmd, noteNum, dur10ms, amp255) {
  const head = 0xAA;
  const cmdB = cmd & 0xFF;
  const noteB = noteNum & 0xFF;
  const durB = Math.max(0, Math.min(255, dur10ms | 0));
  const ampB = Math.max(0, Math.min(255, amp255 | 0));
  const chk = (head ^ cmdB ^ noteB ^ durB ^ ampB) & 0xFF;
  return new Uint8Array([head, cmdB, noteB, durB, ampB, chk]);
}

class PianoSerial {
  /** @type {SerialPort | null} */
  port = null;
  /** @type {WritableStreamDefaultWriter<Uint8Array> | null} */
  writer = null;

  async connect(baudRate) {
    if (!('serial' in navigator)) {
      throw new Error('当前浏览器不支持 Web Serial（建议 Chrome / Edge）。');
    }

    // Must be called from a user gesture.
    this.port = await navigator.serial.requestPort();
    await this.port.open({ baudRate });
    this.writer = this.port.writable?.getWriter() ?? null;
    if (!this.writer) {
      throw new Error('无法获取串口 writer。');
    }
  }

  async disconnect() {
    try {
      if (this.writer) {
        this.writer.releaseLock();
        this.writer = null;
      }
    } finally {
      if (this.port) {
        try { await this.port.close(); } catch {}
        this.port = null;
      }
    }
  }

  async send(u8) {
    if (!this.writer) return;
    await this.writer.write(u8);
  }
}

// UI
const els = {
  amp: document.getElementById('amp'),
  ampOut: document.getElementById('ampOut'),
  connect: document.getElementById('connect'),
  disconnect: document.getElementById('disconnect'),
  panic: document.getElementById('panic'),
  status: document.getElementById('status'),
  piano: document.getElementById('piano'),
  themeToggle: document.getElementById('themeToggle'),
  jianpuInput: document.getElementById('jianpuInput'),
  beatMs: document.getElementById('beatMs'),
  gapMs: document.getElementById('gapMs'),
  seqPlay: document.getElementById('seqPlay'),
  seqStop: document.getElementById('seqStop'),
  seqStatus: document.getElementById('seqStatus'),
  presetList: document.getElementById('presetList'),
};

/** @param {string} msg */
function log(msg) {
  const line = `[${nowTs()}] ${msg}`;
  console.log(line);
}

function setStatus(text) {
  els.status.textContent = text;
}

function setSeqStatus(text) {
  els.seqStatus.textContent = text;
}

function isConnected() {
  return !!pianoSerial.writer;
}

function updateSeqButtons() {
  const connected = isConnected();
  els.seqPlay.disabled = !connected || seqPlaying;
  els.seqStop.disabled = !seqPlaying;
}

function setConnectedUI(connected) {
  els.connect.disabled = connected;
  els.disconnect.disabled = !connected;
  els.panic.disabled = !connected;

  // disable piano keys when disconnected
  for (const btn of els.piano.querySelectorAll('.key')) {
    btn.classList.toggle('key--disabled', !connected);
  }

  updateSeqButtons();
  if (!connected && !seqPlaying) {
    setSeqStatus('等待播放');
  }
}

const pianoSerial = new PianoSerial();
const pressed = new Set(); // notes currently down (sustain mode)
let seqController = null;
let seqPlaying = false;
let activePresetName = '';

function currentAmp() {
  return Number(els.amp.value) | 0;
}

function currentBeatMs() {
  const val = Number(els.beatMs.value);
  return clampNumber(Number.isFinite(val) ? val : 280, 60, 2000);
}

function currentGapMs() {
  const val = Number(els.gapMs.value);
  return clampNumber(Number.isFinite(val) ? val : 30, 0, 500);
}

function waitWithAbort(ms, signal) {
  return new Promise((resolve) => {
    if (ms <= 0) {
      resolve();
      return;
    }
    const id = setTimeout(resolve, ms);
    if (signal) {
      if (signal.aborted) {
        clearTimeout(id);
        resolve();
        return;
      }
      signal.addEventListener('abort', () => {
        clearTimeout(id);
        resolve();
      }, { once: true });
    }
  });
}

// Jianpu: 1-7 middle octave, '.' lower, "'" higher, '-' extends beats, 0 rest.
function parseJianpu(text) {
  const tokens = text
    .replace(/\r/g, '\n')
    .split(/[\s,|/]+/)
    .map((t) => t.trim())
    .filter(Boolean);

  const events = [];
  const errors = [];

  for (const token of tokens) {
    const dashOnly = token.match(/^-+$/);
    if (dashOnly) {
      if (!events.length) {
        errors.push(token);
      } else {
        events[events.length - 1].beats += dashOnly[0].length;
      }
      continue;
    }

    const match = token.match(/^([0-7])([.']*)(-*)$/);
    if (!match) {
      errors.push(token);
      continue;
    }

    const num = match[1];
    const marks = match[2] || '';
    const dashes = match[3] || '';
    const beats = 1 + dashes.length;

    if (num === '0') {
      events.push({ note: null, beats });
      continue;
    }

    const base = JIANPU_BASE.get(num);
    if (!base) {
      errors.push(token);
      continue;
    }

    const up = (marks.match(/'/g) || []).length;
    const down = (marks.match(/\./g) || []).length;
    let offset = up - down;
    if (offset > 1) offset = 1;
    if (offset < -1) offset = -1;

    const note = base + offset * 10;
    events.push({ note, beats });
  }

  return { events, errors };
}

async function stopSequence(silent = false) {
  if (seqController) {
    seqController.abort();
    seqController = null;
  }

  if (seqPlaying) {
    seqPlaying = false;
    updateSeqButtons();
  }

  if (isConnected()) {
    await panicOff();
  }

  if (!silent) {
    setSeqStatus('已停止');
  }
}

async function playSequence(events) {
  if (!events.length) {
    setSeqStatus('没有可播放的音符');
    return;
  }

  await stopSequence(true);

  if (!isConnected()) {
    setSeqStatus('请先连接串口');
    return;
  }

  const controller = new AbortController();
  seqController = controller;
  seqPlaying = true;
  updateSeqButtons();

  const beatMs = currentBeatMs();
  const gapMs = currentGapMs();
  els.beatMs.value = String(beatMs);
  els.gapMs.value = String(gapMs);

  for (let i = 0; i < events.length; i += 1) {
    if (controller.signal.aborted) break;

    const ev = events[i];
    setSeqStatus(`播放中 ${i + 1}/${events.length}`);

    const durMs = Math.max(0, beatMs * ev.beats);
    if (ev.note == null) {
      await waitWithAbort(durMs, controller.signal);
      continue;
    }

    setKeyDownVisual(ev.note, true);
    await noteOn(ev.note);
    await waitWithAbort(durMs, controller.signal);
    await noteOff(ev.note);
    await noteOff(ev.note);
    setKeyDownVisual(ev.note, false);

    if (gapMs > 0) {
      await waitWithAbort(gapMs, controller.signal);
    }
  }

  if (controller.signal.aborted) {
    setSeqStatus('已停止');
  } else {
    setSeqStatus('播放完成');
  }

  seqPlaying = false;
  updateSeqButtons();

  if (seqController === controller) {
    seqController = null;
  }
}

async function noteOn(note) {
  if (!isConnected()) return;
  const frame = buildFrame(0x01, note, 0, currentAmp());
  await pianoSerial.send(frame);
}

async function noteOff(note) {
  if (!isConnected()) return;
  const frame = buildFrame(0x02, note, 0, 0);
  await pianoSerial.send(frame);
}

async function panicOff() {
  if (!isConnected()) return;
  pressed.clear();

  // note_num=0 treated as global off in current firmware
  const frame = buildFrame(0x02, 0, 0, 0);
  await pianoSerial.send(frame);

  // Also send note_off twice for robustness (same as Python GUI)
  await pianoSerial.send(frame);

  for (const btn of els.piano.querySelectorAll('.key')) btn.classList.remove('key--down');
}

function setKeyDownVisual(note, down) {
  const el = els.piano.querySelector(`[data-note="${note}"]`);
  if (!el) return;
  el.classList.toggle('key--down', down);
}

async function handleKeyDown(key) {
  const k = key.toLowerCase();
  const note = KEY_TO_NOTE.get(k);
  if (!note) return;
  if (pressed.has(note)) return;
  pressed.add(note);
  setKeyDownVisual(note, true);
  await noteOn(note);
}

async function handleKeyUp(key) {
  const k = key.toLowerCase();
  const note = KEY_TO_NOTE.get(k);
  if (!note) return;
  if (!pressed.has(note)) return;

  pressed.delete(note);
  setKeyDownVisual(note, false);

  // Send twice to reduce chance of a missed stop
  await noteOff(note);
  await noteOff(note);
}

function buildPiano() {
  els.piano.innerHTML = '';
  for (const item of NOTE_ORDER) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'key';
    btn.dataset.note = String(item.note);
    btn.dataset.k = item.key;

    const label = document.createElement('div');
    label.className = 'key__label';
    label.textContent = item.label;
    btn.appendChild(label);

    // Pointer interactions (mouse/touch/stylus)
    btn.addEventListener('pointerdown', async (ev) => {
      ev.preventDefault();
      if (!isConnected()) return;
      btn.setPointerCapture(ev.pointerId);
      await handleKeyDown(item.key);
    });

    btn.addEventListener('pointerup', async (ev) => {
      ev.preventDefault();
      if (!isConnected()) return;
      await handleKeyUp(item.key);
    });

    btn.addEventListener('pointercancel', async () => {
      if (!isConnected()) return;
      await panicOff();
    });

    els.piano.appendChild(btn);
  }
}

function loadTheme() {
  const saved = localStorage.getItem('pcPianoTheme');
  if (saved === 'light' || saved === 'dark') {
    document.documentElement.dataset.theme = saved;
  } else {
    // default: dark
    document.documentElement.dataset.theme = 'dark';
  }
}

function populatePresets() {
  els.presetList.innerHTML = '';
  for (const preset of JIANPU_PRESETS) {
    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'btn btn--ghost preset-btn';
    btn.textContent = preset.name;
    btn.setAttribute('role', 'listitem');
    btn.dataset.preset = preset.name;
    if (preset.name === activePresetName) {
      btn.classList.add('preset-btn--active');
      btn.setAttribute('aria-pressed', 'true');
    } else {
      btn.setAttribute('aria-pressed', 'false');
    }
    btn.addEventListener('click', () => {
      els.jianpuInput.value = preset.text;
      setSeqStatus(`已载入: ${preset.name}`);
      setActivePreset(preset.name);
    });
    els.presetList.appendChild(btn);
  }
}

function setActivePreset(name) {
  activePresetName = name;
  for (const btn of els.presetList.querySelectorAll('.preset-btn')) {
    const isActive = btn.dataset.preset === name;
    btn.classList.toggle('preset-btn--active', isActive);
    btn.setAttribute('aria-pressed', isActive ? 'true' : 'false');
  }
}

function toggleTheme() {
  const cur = document.documentElement.dataset.theme === 'light' ? 'light' : 'dark';
  const next = cur === 'light' ? 'dark' : 'light';
  document.documentElement.dataset.theme = next;
  localStorage.setItem('pcPianoTheme', next);
}

// Wire events
buildPiano();
loadTheme();
populatePresets();
setConnectedUI(false);

els.amp.addEventListener('input', () => {
  els.ampOut.textContent = String(currentAmp());
});
els.ampOut.textContent = String(currentAmp());

els.themeToggle.addEventListener('click', toggleTheme);

els.connect.addEventListener('click', async () => {
  try {
    setStatus('请求串口权限...');
    await pianoSerial.connect(FIXED_BAUD);
    setStatus(`已连接 @ ${FIXED_BAUD}`);
    setConnectedUI(true);
    log(`Opened serial @ ${FIXED_BAUD}`);
  } catch (e) {
    setStatus('连接失败');
    log(`ERROR connect: ${e?.message ?? e}`);
    await pianoSerial.disconnect();
    setConnectedUI(false);
  }
});

els.disconnect.addEventListener('click', async () => {
  await stopSequence(true);
  await pianoSerial.disconnect();
  setStatus('未连接');
  setConnectedUI(false);
  log('Disconnected');
});

els.panic.addEventListener('click', async () => {
  await stopSequence(true);
  log('panic_off');
});

els.seqPlay.addEventListener('click', async () => {
  const { events, errors } = parseJianpu(els.jianpuInput.value);
  if (errors.length) {
    setSeqStatus(`无法识别: ${errors.join(' ')}`);
    return;
  }
  await playSequence(events);
});

els.seqStop.addEventListener('click', async () => {
  await stopSequence(false);
});

window.addEventListener('keydown', async (ev) => {
  if (ev.repeat) return;
  if (ev.ctrlKey || ev.metaKey || ev.altKey) return;
  if (ev.target && (ev.target.tagName === 'INPUT' || ev.target.tagName === 'TEXTAREA' || ev.target.isContentEditable)) return;
  if (ev.key === 'Escape') {
    await stopSequence(true);
    return;
  }
  await handleKeyDown(ev.key);
});

window.addEventListener('keyup', async (ev) => {
  if (ev.ctrlKey || ev.metaKey || ev.altKey) return;
  if (ev.target && (ev.target.tagName === 'INPUT' || ev.target.tagName === 'TEXTAREA' || ev.target.isContentEditable)) return;
  await handleKeyUp(ev.key);
});

window.addEventListener('blur', async () => {
  // Avoid stuck tone if key-up missed
  if (isConnected()) {
    await stopSequence(true);
    log('Window blur -> panic_off');
  }
});

// If user unplugs device or OS disconnects
if ('serial' in navigator) {
  navigator.serial.addEventListener('disconnect', async () => {
    setStatus('设备断开');
    setConnectedUI(false);
    log('Serial disconnect event');
    await stopSequence(true);
    await pianoSerial.disconnect();
  });
}
