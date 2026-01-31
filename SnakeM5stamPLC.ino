/*
  Project Name: Snake M5StamPLC
  Author: Orazio88 [RoBoRa25 -- https://github.com/RoBoRa25 ]
  Date: [31.01.2026]

  Description:
  This program was created by Orazio88 and handles [brief description of functions].

  MIT License
  Copyright (c) 2025 Orazio Franco <robora2025@gmail.com>

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.

*/

#include <Arduino.h>
#include <M5StamPLC.h>

// =================== Display / Grid ===================
// Display orientation selector:
//  - DISPLAY_LANDSCAPE 0: portrait 135x240 (default)
//  - DISPLAY_LANDSCAPE 1: landscape 240x135
#define DISPLAY_LANDSCAPE 1

#if DISPLAY_LANDSCAPE
#define TFT_ROTATION 1
#define ScreenW 240
#define ScreenH 135

#define UI_H 15
// In landscape, the cell size is constrained by the height (to leave the HUD at the bottom).
// With Height=15, we get CELL=8 (for 135px height, with a 15px HUD).
#define Height 15
#define CELL ((ScreenH - UI_H) / Height)

// Use the entire available grid, leaving 3-cell margins on each side.
// (In practice: 240px / 8px = 30 "theoretical" cells -> 30 - 6 = 24 field cells)
#define SIDE_MARGIN_CELLS 0
#define Width ((ScreenW / CELL) - (2 * SIDE_MARGIN_CELLS))
#else

#define TFT_ROTATION 0
#define ScreenW 135
#define ScreenH 240

#define CELL 9
#define Width 15
#define Height 25
#define UI_H 15
#endif

#define FieldW (Width * CELL)
#define FieldH (Height * CELL)

// Field positioning: in portrait it remains centered (0 as original). In landscape we set a lateral margin of 3 cells per side.
#if DISPLAY_LANDSCAPE
#define FIELD_X0 (SIDE_MARGIN_CELLS * CELL)
#else
#define FIELD_X0 ((ScreenW - FieldW) / 2)
#endif
#define FIELD_Y0 0

// =================== Gameplay ===================
#define START_LEN 4
#define BASE_STEP_MS 260  // initial velocity (lower = faster)
#define MIN_STEP_MS 80
#define SPEEDUP_EVERY 5     // every N foods, accelerates
#define SPEEDUP_MS 12       // how much it accelerates
#define TURBO_FACTOR_NUM 1  // turbo = step_ms * num/den
#define TURBO_FACTOR_DEN 2  // (1/2 = 2x fast)
#define WALLS_KILL 1        // 1 = lethal walls, 0 = edge wraps
#define Grid 1              // 1 = visible 0 = not visible

// =================== Colors RGB565 ===================
#define C_BLACK 0x0000   //0x0000
#define C_WHITE 0xFFFF   //0xFFFF
#define C_GRAY 0xEF7B    //0x7BEF
#define C_DGRAY 0xE739   //0x39E7
#define C_GREEN 0xE007   //0x07E0
#define C_DGREEN 0xA003  //0x03A0
#define C_RED 0x00F8     //0xF800
#define C_YELLOW 0xE0FF  //0xFFE0
#define C_NAVY 0x0F00    //0x000F

// ==================== Framebuffer (field only) ====================
// 135x225 field in RGB565
static uint16_t fieldBuf[FieldH][FieldW];

// =================== Tiles 9x9 ===================
static uint16_t tileEmpty[CELL][CELL];
static uint16_t tileSnake[CELL][CELL];
static uint16_t tileFood[CELL][CELL];

// =================== Snake State ===================
struct Pt {
  int8_t x;
  int8_t y;
};

static Pt snake[Width * Height];
static int snakeLen = 0;

static Pt food;
static uint8_t dir = 1;  // 0=Up 1=Right 2=Down 3=Left
static bool paused = false;
static bool gameOver = false;

static long score = 0;
static int foodsEaten = 0;
static uint32_t stepMs = BASE_STEP_MS;

static uint32_t lastStepAt = 0;


/** MASK HARDWARE  ------------------------------------------------------**/
#define PUSHIMAGE(i) M5StamPLC.Lcd.pushImage(FIELD_X0, FIELD_Y0, FieldW, FieldH, i)
#define LDCFILLRECT(x, y, w, h, color) M5StamPLC.Lcd.fillRect(x, y, w, h, color)
#define LDCSETTEXTCOLOR(color, backgroundcolor) M5StamPLC.Lcd.setTextColor(color, backgroundcolor);
#define LDCSETCURSOR(x, y) M5StamPLC.Lcd.setCursor(x, y)
#define LCDPRINT(...) M5StamPLC.Lcd.printf(__VA_ARGS__)
#define SETTONE(f, t) M5StamPLC.tone(f, t)
#define GETA() M5StamPLC.BtnA.wasReleased()
#define GETB() M5StamPLC.BtnB.wasReleased()
#define GETC() M5StamPLC.BtnC.wasReleased()
#define GETCHOLD() M5StamPLC.BtnC.wasHold()


/** BASE LINE  ---------------------------------------------------------**/
void InitGame(void);
void UpdateGame(void);
void ResetGame(void);
/** DISPLAY RENDER  ----------------------------------------------------**/
void DrawField(void);
/** SOUND  -------------------------------------------------------------**/
void JingleStart(void);
void SfxEat(void);
void JingleGameOver(void);
/** ENGINE  ------------------------------------------------------------**/
void MakeTiles(void);
void BlitTile(int cx, int cy, uint16_t tile[CELL][CELL]);
bool IsOnSnake(int x, int y);
void SpawnFood(void);
int LevelFromScore(void);
void DoStep(void);
/** KEY  ---------------------------------------------------------------**/
void HandleInput(void);
uint32_t CurrentStepMs(void);

//========================================================================
void setup(void) {
  M5StamPLC.begin();
  M5StamPLC.Lcd.setRotation(TFT_ROTATION);
  M5StamPLC.Lcd.fillScreen(C_BLACK);

  // random seed
  randomSeed((uint32_t)esp_random());
  InitGame();
}

//========================================================================
void loop() {
  M5StamPLC.update();
  UpdateGame();
}


/** BASE LINE  ---------------------------------------------------------**/
void InitGame(void) {
  MakeTiles();
  ResetGame();
  JingleStart();
  DrawField();
}

void UpdateGame(void) {
  HandleInput();

  uint32_t now = millis();
  uint32_t stepNow = CurrentStepMs();
  if (!gameOver && !paused && (now - lastStepAt) >= stepNow) {
    lastStepAt = now;
    DoStep();
    DrawField();
  }

  delay(5);
}

void ResetGame(void) {
  score = 0;
  foodsEaten = 0;
  stepMs = BASE_STEP_MS;
  dir = 1;  // right
  paused = false;
  gameOver = false;

  // snake in the center, horizontal
  snakeLen = START_LEN;
  int sx = Width / 2 - (START_LEN / 2);
  int sy = Height / 2;

  for (int i = 0; i < snakeLen; i++) {
    snake[i].x = (int8_t)(sx + i);
    snake[i].y = (int8_t)sy;
  }

  SpawnFood();
  lastStepAt = millis();
}
/**---------------------------------------------------------------------**/

/** DISPLAY RENDER  ----------------------------------------------------**/
void DrawField(void) {
  // background
  for (int y = 0; y < Height; y++) {
    for (int x = 0; x < Width; x++) {
      BlitTile(x, y, tileEmpty);
    }
  }

  // food
  BlitTile(food.x, food.y, tileFood);

  // snake
  for (int i = 0; i < snakeLen; i++) {
    BlitTile(snake[i].x, snake[i].y, tileSnake);
  }

  // push field
  PUSHIMAGE((uint16_t*)&fieldBuf[0][0]);

  // if the field does not fill the entire width (e.g. landscape), clean the side margins
  if (FIELD_X0 > 0) {
    LDCFILLRECT(0, FIELD_Y0, FIELD_X0, FieldH, C_BLACK);
    LDCFILLRECT(FIELD_X0 + FieldW, FIELD_Y0, ScreenW - (FIELD_X0 + FieldW), FieldH, C_BLACK);
  }

  // HUD
  LDCFILLRECT(0, FIELD_Y0 + FieldH, ScreenW, UI_H, C_BLACK);
  LDCSETTEXTCOLOR(C_WHITE, C_BLACK);
  LDCSETCURSOR(2, FIELD_Y0 + FieldH + 3);

  if (gameOver) LCDPRINT("GAME OVER  Sc:%ld", score);
  else if (paused) LCDPRINT("PAUSE  Sc:%ld  Lv:%d", score, LevelFromScore());
  else LCDPRINT("Sc:%ld  Lv:%d", score, LevelFromScore());
}

/**---------------------------------------------------------------------**/

/** SOUND  -------------------------------------------------------------**/
void JingleStart(void) {
  // mini intro 8-bit
  const int notes[] = { 988, 0, 988, 0, 1319, 0, 1568, 0, 1319, 0, 988, 0, 784, 0, 988 };
  const int dur[] = { 80, 30, 80, 30, 110, 30, 140, 40, 110, 30, 110, 40, 120, 40, 220 };
  for (int i = 0; i < (int)(sizeof(notes) / sizeof(notes[0])); i++) {
    if (notes[i] > 0) SETTONE(notes[i], dur[i]);
    delay(dur[i]);
  }
  delay(80);
}

void SfxEat(void) {
  SETTONE(1568, 50);
  delay(55);
  SETTONE(1760, 60);
  delay(70);
}

void JingleGameOver(void) {
  const int notes[] = { 988, 784, 659, 523, 392 };
  const int dur[] = { 120, 120, 140, 160, 240 };
  for (int i = 0; i < 5; i++) {
    SETTONE(notes[i], dur[i]);
    delay(dur[i] + 30);
  }
  delay(120);
}
/**---------------------------------------------------------------------**/

/** ENGINE  ------------------------------------------------------------**/
void MakeTiles(void) {
  for (int y = 0; y < CELL; y++) {
    for (int x = 0; x < CELL; x++) {
      bool border = (x == 0 || y == 0 || x == CELL - 1 || y == CELL - 1);
#if Grid
      tileEmpty[y][x] = border ? C_DGRAY : C_NAVY;
#else
      tileEmpty[y][x] = C_NAVY;
#endif
    }
  }

  // Snake
  for (int y = 0; y < CELL; y++) {
    for (int x = 0; x < CELL; x++) {
      bool border = (x == 0 || y == 0 || x == CELL - 1 || y == CELL - 1);
      tileSnake[y][x] = border ? C_DGREEN : C_GREEN;
    }
  }

  // Food
  for (int y = 0; y < CELL; y++) {
    for (int x = 0; x < CELL; x++) {
      bool border = (x == 0 || y == 0 || x == CELL - 1 || y == CELL - 1);
      bool shine = (x == 2 && y == 2) || (x == 3 && y == 2);
      tileFood[y][x] = border ? C_DGRAY : (shine ? C_YELLOW : C_RED);
    }
  }
}

void BlitTile(int cx, int cy, uint16_t tile[CELL][CELL]) {
  int px = cx * CELL;
  int py = cy * CELL;
  for (int y = 0; y < CELL; y++) {
    for (int x = 0; x < CELL; x++) {
      fieldBuf[py + y][px + x] = tile[y][x];
    }
  }
}

bool IsOnSnake(int x, int y) {
  for (int i = 0; i < snakeLen; i++) {
    if (snake[i].x == x && snake[i].y == y) return true;
  }
  return false;
}

void SpawnFood(void) {
  for (int tries = 0; tries < 2000; tries++) {
    int x = random(0, Width);
    int y = random(0, Height);
    if (!IsOnSnake(x, y)) {
      food.x = (int8_t)x;
      food.y = (int8_t)y;
      return;
    }
  }
  // fallback
  food.x = 0;
  food.y = 0;
}

int LevelFromScore(void) {
  return foodsEaten / 5;
}

void DoStep(void) {
  if (gameOver || paused) return;

  Pt head = snake[snakeLen - 1];
  Pt next = head;

  switch (dir) {
    case 0: next.y--; break;
    case 1: next.x++; break;
    case 2: next.y++; break;
    case 3: next.x--; break;
  }

#if WALLS_KILL
  if (next.x < 0 || next.x >= Width || next.y < 0 || next.y >= Height) {
    gameOver = true;
    JingleGameOver();
    return;
  }
#else
  if (next.x < 0) next.x = Width - 1;
  if (next.x >= Width) next.x = 0;
  if (next.y < 0) next.y = Height - 1;
  if (next.y >= Height) next.y = 0;
#endif

  // collision with the body (note: the tail comes free if you don't eat)
  bool eating = (next.x == food.x && next.y == food.y);

  // if you don't eat, the queue moves: we can ignore collision with the queue cell
  Pt tail = snake[0];

  for (int i = 0; i < snakeLen; i++) {
    if (snake[i].x == next.x && snake[i].y == next.y) {
      if (!eating && next.x == tail.x && next.y == tail.y) break;
      gameOver = true;
      JingleGameOver();
      return;
    }
  }

  if (eating) {
    // grow: add new head without removing tail
    snake[snakeLen] = next;
    snakeLen++;
    foodsEaten++;

    // simple scoring
    score += 10 + LevelFromScore() * 2;

    SfxEat();
    SpawnFood();

    // speed up
    if ((foodsEaten % SPEEDUP_EVERY) == 0 && stepMs > MIN_STEP_MS + SPEEDUP_MS) {
      stepMs -= SPEEDUP_MS;
      SETTONE(1047, 80);
      delay(85);
    }
  } else {
    // advance: shift left and insert head at the bottom
    for (int i = 0; i < snakeLen - 1; i++) snake[i] = snake[i + 1];
    snake[snakeLen - 1] = next;
  }
}

/**---------------------------------------------------------------------**/

/** KEY  ---------------------------------------------------------------**/
void HandleInput(void) {
  if (GETC()) {
    if (gameOver) {
      ResetGame();
      JingleStart();
    } else {
      paused = !paused;
      if (paused) SETTONE(523, 60);
      else SETTONE(784, 60);
      delay(70);
    }
  }

  if (gameOver || paused) return;

  // A = turn left, B = turn right
  if (GETA()) {
    dir = (dir + 3) & 3;
    SETTONE(660, 25);
    delay(28);
  }
  if (GETB()) {
    dir = (dir + 1) & 3;
    SETTONE(740, 25);
    delay(28);
  }
}

uint32_t CurrentStepMs(void) {
  if (!gameOver && !paused && GETCHOLD()) {
    // turbo mentre tieni premuto C
    return (stepMs * TURBO_FACTOR_NUM) / TURBO_FACTOR_DEN;
  }
  return stepMs;
}
/**---------------------------------------------------------------------**/
