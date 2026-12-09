// JokeBear-CoreS3 v0.1.0 - offline animated desktop pet for M5Stack CoreS3.
#include <M5Unified.h>
#include "generated/animations.h"

// RGB565 frames linked into flash by platformio.ini (board_build.embed_files).
extern const uint8_t framesStart[] asm("_binary_assets_generated_frames_bin_start");
extern const uint8_t framesEnd[] asm("_binary_assets_generated_frames_bin_end");

static const size_t FRAME_BYTES = (size_t)FRAME_W * FRAME_H * 2;

static M5Canvas canvas(&M5.Display);  // full-screen back buffer, allocated in PSRAM
static int originX, originY;

static StateId cur = ST_IDLE;
static uint8_t frameIdx = 0;
static uint8_t loopsLeft = 3;
static uint32_t nextFrameAt = 0;
static bool dirty = true;

static const StateId RANDOM_POOL[] = {
    ST_TYPING_CALM, ST_TYPING_FRUSTRATED, ST_REST,   ST_COFFEE,  ST_KEYBOARD,
    ST_BURGER,      ST_LOOK_A,            ST_LOOK_B, ST_WAVE,
};

static uint8_t loopsFor(StateId s) {
  switch (s) {
    case ST_IDLE:   return 2 + random(3);   // 2..4
    case ST_REST:   return 1 + random(2);   // 1..2
    case ST_LOOK_A:
    case ST_LOOK_B: return 1;
    case ST_WAVE:   return 1 + random(2);
    case ST_JUMP:   return 1;
    default:        return 2 + random(2);   // 2..3
  }
}

static void enter(StateId s) {
  cur = s;
  frameIdx = 0;
  loopsLeft = loopsFor(s);
  nextFrameAt = millis();  // show first frame immediately
  dirty = true;
}

static void pickNext() {
  if (cur != ST_IDLE) {
    enter(ST_IDLE);
  } else {
    enter(RANDOM_POOL[random(sizeof(RANDOM_POOL) / sizeof(RANDOM_POOL[0]))]);
  }
}

static void render() {
  const AnimState& a = ANIMS[cur];
  int y = originY;
  if (cur == ST_JUMP) {  // source jump row is a static fallback: hop the frame vertically
    float t = (frameIdx + 0.5f) / a.count;
    y -= (int)(sinf(t * PI) * 14.0f);
  }
  canvas.fillSprite(canvas.color565(BG_R, BG_G, BG_B));
  canvas.pushImage(originX, y, FRAME_W, FRAME_H,
                   (const uint16_t*)(framesStart + (size_t)(a.first + frameIdx) * FRAME_BYTES));
  M5.Display.startWrite();
  canvas.pushSprite(0, 0);
  M5.Display.endWrite();
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 1500) delay(10);

  // CoreS3's default rotation is already landscape; only rotate if it isn't.
  if (M5.Display.width() < M5.Display.height()) M5.Display.setRotation((M5.Display.getRotation() + 1) & 3);
  M5.Display.setBrightness(180);
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  bool ok = canvas.createSprite(M5.Display.width(), M5.Display.height()) != nullptr;
  originX = (M5.Display.width() - FRAME_W) / 2;
  originY = (M5.Display.height() - FRAME_H) / 2;
  M5.Display.fillScreen(M5.Display.color565(BG_R, BG_G, BG_B));

  size_t total = framesEnd - framesStart;
  Serial.printf("[JokeBear] v0.1.0 boot: display %dx%d, canvas=%s\n", M5.Display.width(),
                M5.Display.height(), ok ? "ok" : "FAILED");
  Serial.printf("[JokeBear] frames: %u x %dx%d, %u bytes @%p (aligned4=%d), psram free=%u\n",
                (unsigned)TOTAL_FRAMES, FRAME_W, FRAME_H, (unsigned)total, framesStart,
                ((uintptr_t)framesStart & 3) == 0, (unsigned)ESP.getFreePsram());
  if (total != (size_t)TOTAL_FRAMES * FRAME_BYTES) Serial.println("[JokeBear] ERROR: asset size mismatch");

  randomSeed(esp_random());
  enter(ST_IDLE);
}

void loop() {
  M5.update();

  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    StateId r = (random(100) < 60) ? ST_WAVE : ST_JUMP;
    Serial.printf("[JokeBear] tap (%d,%d) -> %s\n", t.x, t.y, ANIMS[r].name);
    enter(r);
  }

  uint32_t now = millis();
  if ((int32_t)(now - nextFrameAt) >= 0) {
    const AnimState& a = ANIMS[cur];
    if (dirty == false) {
      if (++frameIdx >= a.count) {
        frameIdx = 0;
        if (loopsLeft > 0) loopsLeft--;
        if (loopsLeft == 0) {
          pickNext();
          Serial.printf("[JokeBear] state -> %s\n", ANIMS[cur].name);
        }
      }
    }
    render();
    dirty = false;
    nextFrameAt = now + ANIMS[cur].frameMs;
  }
  delay(2);
}
