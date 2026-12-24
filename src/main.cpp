#include <emscripten.h>
#include <cmath>

// Canvas helpers (virtual size 1280x720)
EM_JS(void, ink, (int c, float a), { const x = Module.x; x.globalAlpha = Math.max(0, Math.min(1, a)); x.fillStyle = x.strokeStyle = "#" + c.toString(16).padStart(6, "0"); });
EM_JS(void, box, (float a, float b, float w, float h), { Module.x.fillRect(a, b, w, h); });
EM_JS(void, oval, (float a, float b, float rx, float ry), { const x = Module.x; x.beginPath(); x.ellipse(a, b, Math.abs(rx), Math.abs(ry), 0, 0, 7); x.fill(); });
EM_JS(void, seg, (float a, float b, float c, float d, float w), { const x = Module.x; x.lineWidth = w; x.lineCap = "round"; x.beginPath(); x.moveTo(a, b); x.lineTo(c, d); x.stroke(); });
EM_JS(void, tri, (float a, float b, float c, float d, float e, float f), { const x = Module.x; x.beginPath(); x.moveTo(a, b); x.lineTo(c, d); x.lineTo(e, f); x.fill(); });
EM_JS(void, sky, (int t, int b), { const x = Module.x, g = x.createLinearGradient(0, 0, 0, 720), h = c => "#" + c.toString(16).padStart(6, "0"); g.addColorStop(0, h(t)); g.addColorStop(1, h(b)); x.globalAlpha = 1; x.fillStyle = g; x.fillRect(-80, -80, 1440, 880); });
EM_JS(void, cam, (float dx, float dy, float z), { const x = Module.x; x.save(); x.translate(640 + dx, 360 + dy); x.scale(z, z); x.translate(-640, -360); });
EM_JS(void, uncam, (), { Module.x.restore(); });
EM_JS(void, words, (const char* s, float a, float b, int size, float reveal), { const x = Module.x; x.save(); x.font = size + "px 'Yuji Syuku', serif"; x.textAlign = "center"; x.textBaseline = "middle"; const w = x.measureText(UTF8ToString(s)).width; x.beginPath(); x.rect(a - w / 2 - 20, b - size, (w + 40) * reveal, size * 2); x.clip(); x.fillText(UTF8ToString(s), a, b); x.restore(); });
// Real artwork in assets/art/<n>.png replaces the silhouette scene
EM_JS(int, art, (int n), { const i = Module.art[n]; if (!i || !i.complete || !i.naturalWidth) return 0; Module.x.globalAlpha = 1; Module.x.drawImage(i, 0, 0, 1280, 720); return 1; });
EM_JS(void, sfx, (const char* n), { const k = UTF8ToString(n); const s = Module.snd[k]; if (s) { s.currentTime = 0; s.play().catch(() => {}); } });
EM_JS(void, hush, (), { for (const k in Module.snd) if (k != "music") Module.snd[k].pause(); });
EM_JS(int, tapped, (), { const t = Module.tap; Module.tap = 0; return t; });
EM_JS(void, setup, (), {
  const c = Module.canvas; Module.x = c.getContext("2d"); Module.tap = 0; Module.art = []; Module.snd = {};
  for (let n = 0; n < 12; n++) { const i = new Image(); i.src = "assets/art/" + n + ".png"; Module.art[n] = i; }
  "music dinner quake scream crash roar rip cry orb power breath slash boom brush dissolve impact click".split(" ").forEach(k => { Module.snd[k] = new Audio("assets/sfx/" + k + ".mp3"); });
  Module.snd.music.loop = true;
  c.addEventListener("pointerdown", e => { const r = c.getBoundingClientRect(), px = (e.clientX - r.left) * 1280 / r.width, py = (e.clientY - r.top) * 720 / r.height; Module.tap = px > 1100 && py < 90 ? 2 : (px > 490 && px < 790 && py > 580 ? 3 : 1); });
});

const int BLK = 0x07050a;

void glow(float x, float y, float r, int c, float a) { for (int i = 5; i > 0; i--) { ink(c, a / 5); oval(x, y, r * i / 5, r * i / 5); } }

// Silhouette: feet at (x,y), hands relative to the neck
void person(float x, float y, float s, float lx, float ly, float rx, float ry, bool kneel = false, int c = BLK) {
  float hip = y - (kneel ? 45 : 110) * s, nk = hip - 90 * s;
  ink(c, 1);
  if (kneel) { seg(x, hip, x + 55 * s, y, 26 * s); seg(x + 55 * s, y, x - 35 * s, y, 20 * s); }
  else { seg(x, hip, x - 30 * s, y, 24 * s); seg(x, hip, x + 30 * s, y, 24 * s); }
  seg(x, hip, x, nk, 46 * s);
  seg(x, nk + 8 * s, x + lx * s, nk + ly * s, 17 * s); seg(x, nk + 8 * s, x + rx * s, nk + ry * s, 17 * s);
  oval(x, nk - 34 * s, 27 * s, 31 * s);
  for (int i = -2; i <= 2; i++) tri(x + i * 11 * s - 9 * s, nk - 52 * s, x + i * 11 * s + 9 * s, nk - 52 * s, x + i * 17 * s, nk - 82 * s + std::abs(i) * 7 * s);
}

void city(float t) { for (int i = 0; i < 18; i++) { float w = 60 + i * 37 % 50, h = 80 + i * 91 % 170; ink(BLK, 1); box(i * 76 - 30, 720 - h, w, h); tri(i * 76 - 30, 720 - h, i * 76 - 30 + w, 720 - h, i * 76, 690 - h); if (i % 3 == 0) glow(i * 76, 720 - h, 40 + 8 * std::sin(t * 9 + i), 0xff7a1a, .6f); } }

void dragon(float x, float y, float s, float t) {
  ink(BLK, 1);
  for (int side = -1; side <= 1; side += 2) for (int i = 0; i < 5; i++) tri(x, y, x + side * (150 + i * 55) * s, y - (230 - i * 50) * s + std::sin(t * 3) * 25, x + side * (90 + i * 55) * s, y + (20 + i * 12) * s);
  for (int i = 0; i < 9; i++) oval(x + std::sin(i * .6f + t * 2) * 30 * s, y + i * 28 * s, (60 - i * 5) * s, 30 * s);
  seg(x, y, x + 20 * s, y - 130 * s, 50 * s); oval(x + 30 * s, y - 140 * s, 55 * s, 34 * s);
  tri(x + 10 * s, y - 160 * s, x - 70 * s, y - 250 * s, x + 35 * s, y - 165 * s);
  for (int i = 0; i < 7; i++) glow(x + (i * 23 % 70) * s, y - (125 + i * 17 % 40) * s, 7 * s, 0xff1a1a, 1);
}

void leviathan(float x, float y, float s, float t) {
  ink(BLK, 1);
  for (int i = 0; i < 16; i++) { float a = x + i * 38 * s, b = y + std::sin(i * .5f + t * 2) * 60 * s; oval(a, b, (70 - i * 3) * s, (58 - i * 3) * s); tri(a - 20 * s, b - 40 * s, a + 20 * s, b - 40 * s, a + 10 * s, b - (110 - i * 5) * s); }
  ink(0x8b0000, 1); tri(x - 70 * s, y, x + 20 * s, y - 5 * s, x - 50 * s, y + 45 * s); glow(x - 10 * s, y - 25 * s, 16 * s, 0xdfffff, 1);
}

void planet(float x, float y, float r, float t) {
  glow(x, y, r * 1.25f, 0x7a0f1f, .5f); ink(0x1a0d14, 1); oval(x, y, r, r);
  for (int i = 0; i < 9; i++) { ink(0xd9481c, .8f); seg(x, y, x + std::cos(i * .7f) * r * .95f, y + std::sin(i * 1.9f) * r * .9f, 3); }
  glow(x - r * .35f, y - r * .2f, r * .14f, 0xffc23a, 1); glow(x + r * .3f, y - r * .25f, r * .2f, 0xffc23a, 1);
  ink(BLK, 1); oval(x, y + r * .4f, r * .55f, r * .16f + std::fabs(std::sin(t * 2)) * r * .1f);
  ink(0xd8cfc0, 1); for (int i = -5; i <= 5; i++) tri(x + i * r * .09f - 8, y + r * .27f, x + i * r * .09f + 8, y + r * .27f, x + i * r * .09f, y + r * .42f);
}

// Armoured giant: the wizard minion and Doom
void titan(float x, float y, float s, int c, int eye, bool staff) {
  ink(c, 1);
  tri(x, y - 250 * s, x - 150 * s, y, x + 150 * s, y);
  box(x - 55 * s, y - 270 * s, 110 * s, 130 * s);
  oval(x - 80 * s, y - 250 * s, 50 * s, 32 * s); oval(x + 80 * s, y - 250 * s, 50 * s, 32 * s);
  oval(x, y - 310 * s, 36 * s, 44 * s);
  for (int d = -1; d <= 1; d += 2) { tri(x + d * 15 * s, y - 335 * s, x + d * 110 * s, y - 430 * s, x + d * 55 * s, y - 310 * s); tri(x + d * 70 * s, y - 270 * s, x + d * 160 * s, y - 330 * s, x + d * 120 * s, y - 240 * s); glow(x + d * 14 * s, y - 315 * s, 10 * s, eye, 1); }
  if (staff) { ink(c, 1); seg(x + 140 * s, y, x + 140 * s, y - 420 * s, 14 * s); glow(x + 140 * s, y - 430 * s, 45 * s, 0x6a1bb0, .9f); }
}

void aura(float x, float y, float r, float t, float a) {
  for (int i = 0; i < 60; i++) { float g = i * 2.4f + t * (3 + i % 4), k = std::fmod(i * .137f + t * .9f, 1.f), d = r * (.3f + k); ink(i % 5 ? 0x050308 : 0x3b1260, a * (1 - k)); seg(x + std::cos(g) * d, y + std::sin(g) * d * .6f, x + std::cos(g + .5f) * d * .9f, y + std::sin(g + .5f) * d * .5f - 30, 4 + i % 9); }
}

void face(float open, float up, float t) {
  float y = 390 - up * 70;
  ink(BLK, 1); oval(640, y, 190, 240); box(560, y + 150, 160, 300); oval(640, 800, 420, 170);
  for (int i = -5; i <= 5; i++) tri(640 + i * 36 - 45, y - 160, 640 + i * 36 + 45, y - 160, 640 + i * 55, y - 330 + std::abs(i) * 22);
  for (int d = -1; d <= 1; d += 2) { ink(0x6b5a80, 1); seg(640 + d * 30, y - 10, 640 + d * 120, y - 40, 5); ink(0x000000, 1); oval(640 + d * 75, y, 46, 20 * open); if (open > .3f) glow(640 + d * 75, y, 13, 0xffffff, 1); }
}

const float DUR[] = {6, 3, 8, 7, 5, 4, 7, 7, 12, 7, 7, 3};
const char* CUE[] = {"dinner", "quake", "roar", "rip", "cry", "orb", "power", "breath", "slash", "boom", "brush", "breath"};
int scene = -1; double start = 0; int beat = -1; bool menu = false;

void go(int n) { scene = n; start = emscripten_get_now(); beat = -1; hush(); if (n < 12) sfx(CUE[n]); }

void draw(int n, float t) {
  float s = std::floor(t * 8) / 8; // held frames, hand-drawn feel
  float bob = std::sin(s * 4) * 6;
  if (art(n)) return;
  if (n <= 1) {
    bool q = n == 1;
    sky(0x5a2a14, 0xd99545);
    ink(0x241008, 1); box(880, 90, 260, 260); sky(0, 0); uncam(); cam(q ? std::sin(t * 70) * 22 : 0, q ? std::cos(t * 53) * 14 : 0, 1.03f + t * .008f);
    sky(0x5a2a14, 0xd99545);
    ink(BLK, 1); box(880, 90, 260, 260); ink(q ? 0xa01810 : 0x1d2b55, 1); box(894, 104, 232, 232); ink(BLK, 1); seg(1010, 100, 1010, 340, 10);
    glow(540, 80, 260, 0xffd27a, .5f); ink(BLK, 1); seg(540, -40, 540, 80, 4); tri(540, 60, 480, 120, 600, 120);
    person(300, 610, 1.3f, 40, q ? -60 : 30 + bob, 90, q ? -40 : 55);
    person(780, 610, 1.2f, -90, q ? -50 : 55, -40, q ? -70 : 30 - bob);
    person(540, 580, .85f, -45, q ? -80 : 40 + bob, 45, q ? -80 : 40 - bob);
    ink(BLK, 1); box(230, 500, 620, 34); box(270, 520, 26, 160); box(790, 520, 26, 160); box(-80, 670, 1440, 130);
    for (int i = 0; i < 3; i++) { ink(0xf3dfb8, 1); oval(380 + i * 160, 495, 38, 10); }
  } else if (n == 2) {
    sky(0x1a0306, 0xc2341a);
    if (t < 2) { planet(640, 300, 90, t); city(t); person(640, 800, 2.6f, -60, -20, 60, -20); ink(BLK, 1); box(0, 0, 250, 720); box(1030, 0, 250, 720); box(0, 0, 1280, 70); box(628, 0, 24, 720); }
    else {
      if (t < 3.6f) dragon(640, 300, 1.4f + (t - 2) * .2f, s);
      else if (t < 5.1f) leviathan(380 - (t - 3.6f) * 90, 320, 1.5f, s);
      else if (t < 6.6f) planet(640, 290, 200 + (t - 5.1f) * 70, s);
      else titan(640, 700, 1.25f, BLK, 0xb45cff, true);
      city(t);
      for (int i = 0; i < 6; i++) person(std::fmod(i * 230 + t * 260, 1400.f) - 60, 715, .45f, -40, -50 + (i % 2) * 30, 40, -60);
      float c = std::fmin(t - 2, 1.f) * 210; ink(0x000000, 1); box(c, 665, 170, 40); box(560 - c / 3, 660, 170, 45); if (c >= 209) glow(380, 670, 60, 0xffa030, .8f);
    }
  } else if (n == 3) {
    sky(0x200408, 0x7a1d14);
    float r = std::fmin(t / 1.5f, 1.f);
    titan(880, 900, 2.0f, 0x0d0910, 0xd06bff, false);
    ink(BLK, 1); tri(150 - r * 500, 230 - r * 320, 640 - r * 500, 40 - r * 320, 1130 - r * 500, 230 - r * 320); box(-80, 640, 1440, 160); box(120, 230, 30, 420); box(1130, 230, 30, 420);
    person(280, 640, 1.2f, 80, -60, 100, -40);
    float lift = std::fmax(t - 2.f, 0.f) * 110;
    if (t < 5) { ink(0x120a16, 1); seg(880, 120, 660, 600 - lift, 80); person(640, 640 - lift, 1.0f, -70, -90, 60, -80); person(720, 640 - lift, .75f, -60, -90, 60, -90); ink(0x120a16, 1); for (int i = 0; i < 4; i++) seg(590 + i * 45, 500 - lift, 610 + i * 45, 640 - lift, 24); }
    else { glow(880, 270, 90, 0x000000, 1); ink(0xd8cfc0, 1); for (int i = 0; i < 6; i++) tri(830 + i * 20, 260, 850 + i * 20, 260, 840 + i * 20, 285); }
  } else if (n == 4) {
    sky(0x12080c, 0x4a1a18); city(t);
    person(640, 660, 1.9f, -35, 90, 35, 90, t > 1);
    if (t > 2.5f) { ink(0x9fd8ff, 1); oval(652, 430 + (t - 2.5f) * 50, 4, 7); }
  } else if (n == 5) {
    sky(0x030208, 0x1a0b26);
    float y = 330 + std::sin(t * 2) * 15, r = 70 + t * 8;
    glow(640, y, r * 3, 0x6a2bd0, .6f); glow(640, y, r, 0xf0e6ff, 1); aura(640, y, r * 1.5f, t, 1);
    float h = std::fmin(t / 3, 1.f); ink(BLK, 1); seg(980, 800, 720 - h * 20, 640 - h * 250, 90); for (int i = 0; i < 4; i++) seg(720 - h * 20, 640 - h * 250, 640 + i * 28, 590 - h * 260 - i % 2 * 20, 24);
  } else if (n == 6) {
    sky(0x0b0412, 0x5b2a86);
    uncam(); cam(0, 0, 1 + t * t * .012f);
    float a = t * 1.6f;
    aura(640, 380, 420, t + 9, .8f);
    person(640 + std::sin(t * 60) * 4, 700, 1.8f, -130 * std::fabs(std::cos(a)) - 20, 40, 130 * std::fabs(std::cos(a)) + 20, 40);
    ink(BLK, 1); oval(640 + std::sin(a) * 22, 700 - 234 * 1.8f, 30, 40);
    aura(640, 380, 250, t, .6f);
  } else if (n == 7) {
    sky(0x040206, 0x2a1038); aura(640, 420, 520, t * .5f, .7f);
    float up = 1 - std::fmin(std::fmax((t - 1) / 1.5f, 0.f), 1.f);
    face(std::fmax(std::fmin((t - 4) * 1.2f, 1.f), 0.f) + (t < 1 ? 1 : 0), up, t);
    if (t > 5) for (int i = 0; i < 30; i++) glow(640 + std::sin(i * 3.1f) * i * (t - 5) * 4, 520 + i * (t - 5) * 6, 22 + i, 0x000000, .5f);
  } else if (n == 8) {
    int k = (int)(t / 3); float u = t - k * 3;
    sky(0x14040a, k % 2 ? 0x3d1d5c : 0x9a2a18);
    if (u < 2.3f) { if (k == 0) dragon(880, 300, 1, s); else if (k == 1) leviathan(760, 320, 1, s); else if (k == 2) planet(900, 300, 190, s); else titan(900, 700, 1.1f, BLK, 0xb45cff, true); }
    city(t);
    float x = u < 1.2f ? 220 : 220 + std::fmin((u - 1.2f) * 2200, 800.f), y = u < 1.2f ? 640 : 420;
    aura(x, y - 120, 110, t, .8f); person(x, y, 1.0f, -80, 30, 110, -50);
    if (u > 1.5f && u < 2.3f) { ink(0xffffff, 1); seg(560, 560, 1180, 90, 26 * (2.3f - u)); }
    if (u >= 2.3f) { ink(0xffffff, (2.7f - u) * 2.5f); box(-80, -80, 1440, 880); glow(900, 300, (u - 2.3f) * 500, BLK, .8f); }
  } else if (n == 9) {
    sky(0x08070a, 0x4b3038); uncam(); cam(0, 0, 1 + t * .012f);
    for (int i = 0; i < 40; i++) { ink(0x151015, 1); float x = i * 197 % 1280, y = 420 + i * 83 % 260; tri(x, y, x + 30 + i % 40, y - 25, x + 55, y + 15); }
    for (int i = 0; i < 6; i++) { float x = 650 + i * 110, y = 470 - (i % 3) * 60; ink(0x241a22, 1); oval(x, y, 70 - i * 4, 70 - i * 4); }
    titan(930, 500, 1.15f, 0x3a3940, 0xff2a2a, false);
    ink(0x241a22, 1); box(800, 480, 260, 60);
    ink(BLK, 1); tri(-80, 800, 210, 610, 640, 800);
    aura(235, 590, 45, t, .9f); person(235, 640, .5f, -35, 90, 35, 90);
  } else {
    sky(0x000000, 0x000000);
    float h = std::fmin(t, 1.f) * 190;
    ink(0x15121a, 1); box(190, 360 - h, 900, h * 2); ink(0x5a3418, 1); box(165, 345 - h, 950, 26); box(165, 350 + h, 950, 26);
    ink(0xf4f1ff, 1); if (t > 1) words("The Fallen Mortal", 640, 360, 104, std::fmin((t - 1) / 3.f, 1.f));
    if (t > 5) for (int i = 0; i < 70; i++) glow(i * 367 % 1280, i * 211 % 720, (t - 5 - i % 7 * .1f) * 110, 0x000000, 1);
  }
}

void title(float t) {
  sky(0x000000, 0x000000);
  float u = std::fmin(t / 2.5f, 1.f);
  if (!art(11)) { aura(640, 420, 420, t * .4f, .5f * u); ink(0x3a2450, u * .5f); oval(640, 390, 205, 255); face(t > 1.2f ? 1 : 0, 0, t); }
  if (t > 1 && t < 3) glow(640, 500, (t - 1) * 120, 0x000000, .5f);
  if (t > 3) {
    if (!menu) { menu = true; sfx("impact"); sfx("music"); }
    float k = t - 3; if (k < .4f) { ink(0xffffff, 1 - k * 2.5f); box(-80, -80, 1440, 880); }
    ink(0x000000, .75f); words("The Fallen Mortal", 645, 107, 100, 1); ink(0xf4f1ff, 1); words("The Fallen Mortal", 640, 102, 100, 1);
    ink(0x8f0e12, 1); box(510, 605, 260, 74); tri(510, 605, 470, 642, 510, 679); tri(770, 605, 810, 642, 770, 679);
    ink(0xffffff, 1); words("Play", 640, 642, 46, 1);
  }
}

void frame() {
  int tap = tapped();
  if (scene < 0) { sky(0x000000, 0x000000); ink(0xd8d2e4, 1); words("Tap to begin", 640, 360, 44, 1); if (tap) { sfx("music"); go(0); } return; }
  float t = (emscripten_get_now() - start) / 1000.0;
  if (tap == 2 && scene < 11) { go(11); return; }
  if (scene == 11) { cam(0, 0, 1); title(t); uncam(); if (tap == 3 && menu) { sfx("click"); } return; }
  int b = -1;
  if (scene == 1 && t > .8f) b = 0; if (scene == 2) b = t > 6.6f ? 2 : t > 2 ? 1 : -1; if (scene == 8) b = (int)(t / 3); if (scene == 10 && t > 5) b = 0;
  if (b != beat) { beat = b; if (b >= 0) sfx(scene == 1 ? "scream" : scene == 2 ? (b == 1 ? "crash" : "roar") : scene == 8 ? "slash" : "dissolve"); }
  bool shake = scene == 2 || scene == 3 || scene == 6;
  cam(shake ? std::sin(t * 61) * 6 : 0, shake ? std::cos(t * 47) * 5 : 0, 1.02f);
  draw(scene, t);
  uncam();
  float f = std::fmax(1 - t * 3, 1 - (DUR[scene] - t) * 3);
  if (scene < 10 && f > 0) { ink(0x000000, f); box(0, 0, 1280, 720); }
  ink(0xffffff, .7f); words("Skip", 1200, 45, 30, 1);
  if (t >= DUR[scene]) go(scene + 1);
}

int main() { setup(); emscripten_set_main_loop(frame, 0, 1); }
