#include <emscripten.h>

// Plays assets/frames/1..480 (.png or .jpg) at 8 fps. A missing number holds the previous frame.
EM_JS(void, setup, (int total), {
  const c = Module.canvas, x = c.getContext("2d");
  const S = Module.S = { x: x, total: total, img: [], done: 0, snd: {}, cues: {}, tap: 0 };
  for (let n = 1; n <= total; n++) {
    const i = new Image();
    i.onload = () => { i.ok = true; S.done++; };
    i.onerror = () => { if (i.src.endsWith("png")) i.src = "assets/frames/" + n + ".jpg"; else S.done++; };
    i.src = "assets/frames/" + n + ".png";
    S.img[n] = i;
  }
  const sound = k => S.snd[k] || (S.snd[k] = new Audio("assets/sfx/" + k + ".mp3"));
  sound("music").loop = true; sound("click");
  fetch("assets/cues.txt").then(r => r.text()).then(t => t.split("\n").forEach(l => {
    const p = l.trim().split(" ");
    if (p.length == 2) { (S.cues[p[0]] = S.cues[p[0]] || []).push(p[1]); sound(p[1]); }
  }));
  c.addEventListener("pointerdown", e => {
    const r = c.getBoundingClientRect(), px = (e.clientX - r.left) * 1280 / r.width, py = (e.clientY - r.top) * 720 / r.height;
    S.tap = px > 1100 && py < 90 ? 2 : (px > 490 && px < 790 && py > 580 ? 3 : 1);
  });
});

EM_JS(int, loaded, (), { return Module.S.done >= Module.S.total; });
EM_JS(int, percent, (), { return Math.floor(100 * Module.S.done / Module.S.total); });
EM_JS(int, tapped, (), { const t = Module.S.tap; Module.S.tap = 0; return t; });

EM_JS(void, play, (const char* name), {
  const s = Module.S.snd[UTF8ToString(name)];
  if (s) { s.currentTime = 0; s.play().catch(() => {}); }
});

EM_JS(void, cue, (int frame), { (Module.S.cues[frame] || []).forEach(k => { const s = Module.S.snd[k]; s.currentTime = 0; s.play().catch(() => {}); }); });

EM_JS(void, show, (int frame), {
  const S = Module.S, x = S.x;
  x.fillStyle = "#000"; x.fillRect(0, 0, 1280, 720);
  for (let n = frame; n > 0; n--) if (S.img[n].ok) { x.drawImage(S.img[n], 0, 0, 1280, 720); break; }
});

EM_JS(void, label, (const char* text, int px, int py, int size), {
  const x = Module.S.x;
  x.font = size + "px 'Yuji Syuku', serif"; x.textAlign = "center"; x.textBaseline = "middle";
  x.fillStyle = "#000"; x.fillText(UTF8ToString(text), px + 3, py + 3);
  x.fillStyle = "#fff"; x.fillText(UTF8ToString(text), px, py);
});

EM_JS(void, button, (), { const x = Module.S.x; x.fillStyle = "#8f0e12"; x.fillRect(510, 605, 260, 74); });

const int TOTAL = 480;
const double FPS = 8;
int state = 0; // 0 waiting, 1 intro, 2 menu
int last = 0;
double start = 0;

void menu() { state = 2; show(TOTAL); }

void tick() {
  int tap = tapped();
  if (state == 0) {
    show(0);
    if (!loaded()) { label("Loading", 640, 330, 44); label(EM_ASM_INT({ return 0; }) ? "" : "", 640, 390, 1); return; }
    label("Tap to begin", 640, 360, 44);
    if (tap) { state = 1; start = emscripten_get_now(); play("music"); }
    return;
  }
  if (state == 1) {
    int frame = 1 + (int)((emscripten_get_now() - start) * FPS / 1000);
    if (tap == 2 || frame > TOTAL) { menu(); return; }
    while (last < frame) cue(++last);
    show(frame);
    label("Skip", 1200, 45, 30);
    return;
  }
  show(TOTAL);
  label("The Fallen Mortal", 640, 102, 100);
  button();
  label("Play", 640, 642, 46);
  if (tap == 3) play("click");
}

int main() { setup(TOTAL); emscripten_set_main_loop(tick, 0, 1); }
