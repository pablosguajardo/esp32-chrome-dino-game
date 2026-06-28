# 🦖 Chrome Dino – ESP32‑S3 + ST7789 (170x320)

A faithful recreation of the **Google Chrome Dino game**, designed for **ESP32‑S3** using a **170x320 ST7789 TFT display** and hardware buttons.

This project includes:

- Smooth double-buffered rendering
- Sprite-based animation (LDPI accurate)
- Realistic physics
- Crouch and jump mechanics
- Dynamic clouds
- Progressive speed increase
- Score blink effect at 100-point milestones
- Sound effects (jump, milestone, death)
- Clean collision system


---

## Video:
[![VIDEO](https://i.ytimg.com/vi/kqicJz02JSA/oardefault.jpg?sqp=-oaymwEoCM0CENAFSFqQAgHyq4qpAxcIARUAAIhC2AEB4gEKCBgQAhgGOAFAAQ==&rs=AOn4CLDW9v3ypK0lbw7WIkUc_KNXKmoYoA&usqp=CCk)](https://www.youtube.com/shorts/kqicJz02JSA)

---

# 📦 Hardware Requirements

- ESP32‑S3
- ST7789 TFT display (170x320)
- 2 push buttons (Jump + Crouch)
- Passive buzzer
- 3.3V power

---

# 📌 Pin Configuration

## ✅ TFT (ST7789) – Used Pins

Configured in `TFT_eSPI/User_Setup.h`:

```cpp
#define TFT_MISO -1
#define TFT_MOSI 35
#define TFT_SCLK 18
#define TFT_CS   15
#define TFT_DC   13
#define TFT_RST  14
#define TFT_BL   45
#define SPI_FREQUENCY 40000000
```

⚠️ Do NOT use these pins for other peripherals.

---

## ✅ Game Controls

| Function | GPIO |
|----------|------|
| Jump     | 4    |
| Crouch   | 5    |
| Buzzer   | 7    |

Buttons use `INPUT_PULLUP`.

---

# ⚙️ TFT_eSPI Configuration

1. Open:
   ```
   Documents/Arduino/libraries/TFT_eSPI/User_Setup.h
   ```

2. Disable other setups.
3. Define ST7789 driver:
   ```cpp
   #define ST7789_DRIVER
   ```

4. Set resolution:
   ```cpp
   #define TFT_WIDTH  320
   #define TFT_HEIGHT 170
   ```

5. Apply pin configuration listed above.

---

# 🧠 Game Architecture

## 🎮 Game States

```cpp
STATE_TEST
STATE_PLAY
STATE_GAMEOVER
```

- **STATE_TEST** → Animated intro screen
- **STATE_PLAY** → Main game loop
- **STATE_GAMEOVER** → Death screen

---

## 🖼 Rendering System

Uses:
```cpp
TFT_eSprite frameBuffer
```

Rendering flow:

1. Draw everything to sprite buffer
2. Push buffer to display using:
   ```cpp
   frameBuffer.pushSprite(0,0);
   ```

✅ Eliminates flickering  
✅ Smooth animation  

---

## 🦖 Dino Mechanics

### Jump

- Triggered when button 4 is pressed
- Uses gravity system:
  ```cpp
  velocityY += gravity;
  dinoY += velocityY;
  ```

- Jump force:
  ```cpp
  jumpForce = -13.5;
  ```

---

### Crouch

- Active while button 5 is held
- Switches to crouch sprites
- Uses reduced hitbox height

---

## 🌵 Obstacles

Obstacle types:
- 6 small cactus
- 5 large cactus
- 1 pterodactyl

Dynamic grouping:
- Small cactus can spawn in pairs
- Pterodactyl spawns after 300 score
- Speed scales every 5 seconds

---

## ☁️ Clouds System

- Up to 3 simultaneous clouds
- Random spawn delay
- Independent horizontal movement
- Random vertical positions

---

## 💥 Collision Logic

Separate logic for:

- Cactus
- Pterodactyl
- Crouched hitbox
- Jumping hitbox

Collision uses rectangular overlap:

```cpp
dinoBottom > cactusTop &&
dinoTop < GROUND_Y
```

---

# 🏆 Score System

- Score increases by 2 per frame
- Displayed as 4-digit value
- Divided by 10 for realism (Chrome-like scaling)

---

## 🎯 Milestone Effect (Every 100 Points)

At each multiple of 100:

- Score blinks for 800ms
- “Tu‑nin” sound plays
- No repeat trigger until next hundred

Reset correctly after death.

---

# 🔊 Sound System

| Event        | Sound |
|-------------|-------|
| Jump        | 1200Hz – 50ms |
| 100 Points  | 1500Hz → 2200Hz |
| Death       | 400Hz – 300ms |

Implemented with:

```cpp
tone(BUZZER_PIN, frequency, duration);
```

Compatible with ESP32‑S3.

---

# 🚀 How To Run

1. Install Arduino IDE
2. Install:
   - ESP32 Board Package
   - TFT_eSPI library
3. Configure `User_Setup.h`
4. Upload sketch
5. Open Serial Monitor (115200) for debug

---

# 📈 Gameplay Logic Summary

| Mechanic | Behavior |
|----------|----------|
| Jump     | Physics-based gravity |
| Crouch   | Reduced hitbox |
| Obstacles| Random selection & spacing |
| Speed    | Increases every 5 seconds |
| Clouds   | Ambient parallax effect |
| Score    | Continuous increment |
| Milestone| Visual + audio feedback |
| Death    | Freeze state + sound |

---

# ✅ Performance Notes

- Uses sprite buffer for stable 40MHz SPI
- Avoids heavy delays
- Optimized collision checks
- Designed specifically for ESP32‑S3


---

# 📄 License

Educational / Personal Use  
Inspired by Google Chrome Dino Game  

---

# 👨‍💻 Author

ESP32‑S3 ST7789 Chrome Dino implementation  
Fully sprite-based, hardware optimized.
