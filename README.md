# Snake M5StamPLC 🐍🎮

*Homebrew* version of **Snake** for **M5StamPLC** (M5Stack ecosystem), developed in Arduino/C++.

The game uses a **grid-based playfield** with a bottom **HUD bar** showing **Score** and **Level**. 
Rendering is done using a **back-buffer** (framebuffer) pushed to the LCD to reduce flicker.

- **Landscape mode (default):** **30×15** cells, **8×8 px** each + **15 px** HUD  
- **Portrait mode:** **15×25** cells, **9×9 px** each + **15 px** HUD

> Orientation is controlled at compile-time via `#define DISPLAY_LANDSCAPE 1`.

---

## ✨ Features

- ✅ Classic Snake gameplay (eat food, grow, avoid collisions)
- ✅ **Level & speed system**: speed increases every **5 foods** (down to a minimum)
- ✅ **Turbo mode**: hold **BtnC** to temporarily move faster
- ✅ **Pause / Resume** toggle
- ✅ **Game Over** state + quick restart
- ✅ Configurable **walls behavior**:
  - `WALLS_KILL = 1` → walls are lethal  
  - `WALLS_KILL = 0` → wrap around edges
- ✅ Optional **visible grid** overlay (`Grid = 1`)
- ✅ Sound effects: start jingle, eat SFX, game-over jingle (+ short tone on speed-up)

---

## 🕹️ Controls

| Button   | Function |
|----------|----------|
| **BtnA** | Turn left |
| **BtnB** | Turn right |
| **BtnC** | Pause / Resume *(press)* · Restart *(when Game Over)* · Turbo *(hold)* |

> Turning is **relative** (left/right), not absolute direction buttons.

---

## 🧱 Supported hardware

- **M5StamPLC**

---

## 🛠️ Build and upload

1. Install **Arduino IDE**
2. Install/enable the **M5Stack** board support and required libraries
3. Open `Snake M5 stamPLC.ino`
4. Select the correct board and serial port
5. Compile and upload

---

## ⚙️ Configuration (quick tweaks)

Inside the sketch you can tune:

- **Orientation**
  - `DISPLAY_LANDSCAPE` (1 = landscape, 0 = portrait)
- **Walls**
  - `WALLS_KILL` (1 = die on walls, 0 = wrap)
- **Grid overlay**
  - `Grid` (1 = visible, 0 = hidden)
- **Speed / difficulty**
  - `BASE_STEP_MS`, `MIN_STEP_MS`
  - `SPEEDUP_EVERY`, `SPEEDUP_MS`
- **Turbo**
  - `TURBO_FACTOR_DEN` (default `2` = 2× faster while holding BtnC)

---

## 📁 Project structure

- `Snake M5 stamPLC.ino` → main game logic (input, movement, collisions, score/level, rendering, sounds)

---

## 📸 Project photos in action

Images are in the `images/` folder:

![Snake on M5StamPLC - screenshot 1](images/snake_m5stamplc_1.jpg)  
![Snake on M5StamPLC - screenshot 2](images/snake_m5stamplc_2.jpg)

---

## 🎥 Demo video

Watch the project in action here:

- 📸 Instagram: https://www.instagram.com/r0b0ra_2025

---

## 📜 Credits and license

📄 **License:** MIT (see the header in the `.ino` file / `LICENSE` if provided)

---

## 👤 Author

- **Orazio88**  
  Adaptation and development for **M5StamPLC**, graphics, controls, and sound handling.
