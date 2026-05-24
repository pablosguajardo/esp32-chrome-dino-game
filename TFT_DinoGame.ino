/*
=====================================================
 CHROME DINO – SPRITE REAL LDPI (1x)
 Pantalla ST7789 170x320
=====================================================
*/

#include <TFT_eSPI.h>
#include <SPI.h>
#include "esp_log.h"
#include "dino_run1.h"
#include "dino_run2.h"
#include "dino_run3.h"
#include "dino_dead.h"
#include "dino_crouch1.h"
#include "dino_crouch2.h"

#include "cactus_small_1.h"
#include "cactus_small_2.h"
#include "cactus_small_3.h"
#include "cactus_small_4.h"
#include "cactus_small_5.h"
#include "cactus_small_6.h"

#include "cactus_big_1.h"
#include "cactus_big_2.h"
#include "cactus_big_3.h"
#include "cactus_big_4.h"
#include "cactus_big_5.h"
#include "cactus_big_6.h"
#include "cloud_1.h"
#include "ground_strip.h"
#include "ptero_1.h"
#include "ptero_2.h"

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite frameBuffer = TFT_eSprite(&tft);  // ✅ doble buffer

// ==========================================================
// Dibujado manual con transparencia real (ignora 0xF81F)
// ==========================================================
void drawSpriteTransparent(int x, int y, int w, int h, const uint16_t* sprite) {
  for (int yy = 0; yy < h; yy++) {
    for (int xx = 0; xx < w; xx++) {
      uint16_t color = pgm_read_word(&sprite[yy * w + xx]);
      if (color != 0xF81F) {  // Color clave transparente
        frameBuffer.drawPixel(x + xx, y + yy, color);
      }
    }
  }
}

#define SCREEN_W 320
#define SCREEN_H 170
#define BTN_JUMP 4
#define BTN_CROUCH 5
/*
 Pines usados por la pantalla ST7789 (ESP32‑S3)

 TFT_MOSI  -> 35
 TFT_SCLK  -> 18
 TFT_CS    -> 15
 TFT_DC    -> 13
 TFT_RST   -> 14
 TFT_BL    -> 45

 NO usar esos pines para periféricos extra.
*/

#define BUZZER_PIN 7

#define BG_COLOR TFT_WHITE
#define GAME_COLOR TFT_BLACK

#define GROUND_Y (SCREEN_H - 20)

#define DINO_X 40
#define DINO_W 44
#define DINO_H 47

// Coordenadas reales del sprite sheet (LDPI)
#define DINO_SPRITE_X 848
#define DINO_SPRITE_Y 2

float dinoY = GROUND_Y;
float velocityY = 0;

const float gravity = 1.0;      // Ajustamos para que no caiga tan abrupto
const float jumpForce = -13.5;  // Aproximadamente el doble de altura actual

bool isJumping = false;
bool isCrouching = false;
bool gameOver = false;

enum GameState {
  STATE_TEST,
  STATE_PLAY,
  STATE_GAMEOVER
};

GameState gameState = STATE_TEST;

#define CACTUS_W 25
#define CACTUS_H 50
#define CACTUS_SPRITE_X 228
#define CACTUS_SPRITE_Y 2

int obstacleX = 320;
int obstacleGap = 200;
int gameSpeed = 4;
int score = 0;
int highScore = 0;  // ✅ High score estilo Chrome
unsigned long lastSpeedIncrease = 0;

// 🌵 Estructura tipo Chrome
struct Obstacle {
  const uint16_t* sprite;
  int width;
  int height;
};

Obstacle cactusTypes[] = {
  { cactus_small_1, CACTUS_SMALL_1_W, 35 },
  { cactus_small_2, CACTUS_SMALL_2_W, 35 },
  { cactus_small_3, CACTUS_SMALL_3_W, 35 },
  { cactus_small_4, CACTUS_SMALL_4_W, 35 },
  { cactus_small_5, CACTUS_SMALL_5_W, 35 },
  { cactus_small_6, CACTUS_SMALL_6_W, 35 },
  { cactus_big_1, CACTUS_BIG_1_W, 50 },
  { cactus_big_2, CACTUS_BIG_2_W, 50 },
  { cactus_big_3, CACTUS_BIG_3_W, 50 },
  { cactus_big_4, CACTUS_BIG_4_W, 50 },
  { cactus_big_5, CACTUS_BIG_5_W, 50 },
  { ptero_1, PTERO_1_W, 36 }  // índice 11
};

int currentCactus = 0;
int cactusGroupSize = 1;  // ✅ agrupaciones tipo Chrome
int pteroY = 0;           // ✅ altura fija del pterodáctilo

#define MAX_CLOUDS 3

struct Cloud {
  int x;
  int y;
  bool active;
};

Cloud clouds[MAX_CLOUDS];

int cloudSpeed = 2;
unsigned long lastCloudSpawn = 0;
unsigned long nextCloudDelay = 3000;

unsigned long lastFrame = 0;
const int frameDelay = 100;  // velocidad animación caminar (ms)
int runFrame = 0;
unsigned long lastPteroAnim = 0;
bool pteroFlap = false;

bool scoreBlink = false;
unsigned long blinkStart = 0;
int lastHundred = 0;
bool deathSoundPlayed = false;

// ===== Sistema simple de audio =====
unsigned long soundTimer = 0;
int soundState = 0;   // 0=idle, 1=100pts paso1, 2=100pts paso2


// ==========================================================

int groundOffset = 0;

void drawGround() {

  if (!gameOver) {
    groundOffset -= gameSpeed;
  }

  if (groundOffset <= -GROUND_STRIP_W) {
    groundOffset = 0;
  }

  // Dibujar dos veces para efecto infinito (con transparencia)
  drawSpriteTransparent(
    groundOffset,
    GROUND_Y,
    GROUND_STRIP_W,
    GROUND_STRIP_H,
    ground_strip);

  drawSpriteTransparent(
    groundOffset + GROUND_STRIP_W,
    GROUND_Y,
    GROUND_STRIP_W,
    GROUND_STRIP_H,
    ground_strip);
}

void drawDino() {

  int top;

  // ✅ Si está agachado y en el suelo
  if (isCrouching && !isJumping && !gameOver) {

    top = GROUND_Y - DINO_CROUCH1_H;

    static unsigned long lastCrouchAnim = 0;
    static bool crouchFrame = false;

    if (millis() - lastCrouchAnim > 120) {
      crouchFrame = !crouchFrame;
      lastCrouchAnim = millis();
    }

    drawSpriteTransparent(
      DINO_X,
      top,
      DINO_CROUCH1_W,
      DINO_CROUCH1_H,
      (crouchFrame ? dino_crouch2 : dino_crouch1)
    );
    return;
  }

  top = dinoY - DINO_RUN1_H;

  // ✅ Si está muerto → mostrar sprite muerto y no animar
  if (gameOver) {
    drawSpriteTransparent(
      DINO_X,
      top,
      DINO_DEAD_W,
      DINO_DEAD_H,
      dino_dead);
    return;
  }

  // Alternar frames solo si está corriendo en el suelo
  if (!isJumping) {
    if (millis() - lastFrame > frameDelay) {
      runFrame++;
      if (runFrame > 2) runFrame = 0;
      lastFrame = millis();
    }
  }

  if (runFrame == 0) {
    drawSpriteTransparent(
      DINO_X,
      top,
      DINO_RUN1_W,
      DINO_RUN1_H,
      dino_run1);
  } else if (runFrame == 1) {
    drawSpriteTransparent(
      DINO_X,
      top,
      DINO_RUN2_W,
      DINO_RUN2_H,
      dino_run2);
  } else {
    drawSpriteTransparent(
      DINO_X,
      top,
      DINO_RUN3_W,
      DINO_RUN3_H,
      dino_run3);
  }
}

void drawTestSprites() {

  static int testPteroX = SCREEN_W;
  static unsigned long lastAnim = 0;
  static bool flap = false;
  static unsigned long waitStart = 0;
  static unsigned long waitDuration = 0;
  static bool waiting = true;

  // ✅ Piso SIN animación (estático)
  drawSpriteTransparent(
    0,
    GROUND_Y,
    GROUND_STRIP_W,
    GROUND_STRIP_H,
    ground_strip);
  drawSpriteTransparent(
    GROUND_STRIP_W,
    GROUND_Y,
    GROUND_STRIP_W,
    GROUND_STRIP_H,
    ground_strip);

  // Dino quieto
  int dinoTop = GROUND_Y - DINO_RUN1_H;

  drawSpriteTransparent(
    DINO_X,
    dinoTop,
    DINO_RUN1_W,
    DINO_RUN1_H,
    dino_run1);

  // Animación alas
  if (millis() - lastAnim > 120) {
    flap = !flap;
    lastAnim = millis();
  }

  int pteroYIntro = GROUND_Y - 110;  // ✅ más arriba

  // ✅ Lógica nueva: siempre espera entre 6 y 10 segundos
  if (waiting) {

    if (waitDuration == 0) {
      waitDuration = random(6000, 10001);
      waitStart = millis();
    }

    if (millis() - waitStart >= waitDuration) {
      waiting = false;
      waitDuration = 0;
      testPteroX = SCREEN_W + 20;
    }

  } else {

    testPteroX -= 3;

    if (testPteroX < -PTERO_1_W) {
      waiting = true;
    }

    drawSpriteTransparent(
      testPteroX,
      pteroYIntro,
      PTERO_1_W,
      PTERO_1_H,
      (flap ? ptero_2 : ptero_1));
  }
}

// ==========================================================

void resetGame() {

  // ✅ Guardar high score inmediatamente al morir
  if (score > highScore) {
    highScore = score;
  }

  dinoY = GROUND_Y;
  velocityY = 0;

  // ✅ Reiniciar completamente obstáculo
  currentCactus = 0;
  cactusGroupSize = 1;
  obstacleX = SCREEN_W + 150;

  // ✅ Reset pterodáctilo
  pteroFlap = false;
  pteroY = 0;
  lastPteroAnim = millis();

  gameOver = false;
  deathSoundPlayed = false;
  score = 0;
  lastHundred = 0;          // ✅ reset múltiplos de 100
  scoreBlink = false;       // ✅ reset blink
  gameSpeed = 4;
  lastSpeedIncrease = millis();
}

// ==========================================================

void setup() {

  pinMode(BTN_JUMP, INPUT_PULLUP);
  pinMode(BTN_CROUCH, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.begin(115200);
  delay(500);
  Serial.println("Dino iniciado");

  // ✅ Remove LEDC warning logs (keep using tone())
  //esp_log_level_set("ledc", ESP_LOG_NONE);

  tft.init();
  tft.setRotation(3);
  frameBuffer.createSprite(SCREEN_W, SCREEN_H);
  frameBuffer.fillSprite(BG_COLOR);
  frameBuffer.pushSprite(0, 0);

  resetGame();
}

// ==========================================================
void loopTestNoBorrar() {
  tft.fillScreen(TFT_RED);
  delay(2500);
  tft.fillScreen(TFT_BLUE);
  delay(2500);
}
void loop() {

  // Simplificamos loop para evitar problemas con WDT
  delay(1);

  if (gameState == STATE_TEST) {

    frameBuffer.fillSprite(BG_COLOR);
    drawTestSprites();
    frameBuffer.pushSprite(0, 0);

    if (digitalRead(BTN_JUMP) == LOW) {
      delay(300);
      gameState = STATE_PLAY;
      resetGame();
    }

    return;
  }

  if (!gameOver) {

    // ✅ Saltar
    if (digitalRead(BTN_JUMP) == LOW && !isJumping && !isCrouching) {
      velocityY = jumpForce;
      isJumping = true;
      tone(BUZZER_PIN, 1200, 50);  // ✅ sonido pequeño al saltar
    }

    // ✅ Agacharse (solo en suelo)
    if (digitalRead(BTN_CROUCH) == LOW && !isJumping) {
      isCrouching = true;
    } else {
      isCrouching = false;
    }

    velocityY += gravity;
    dinoY += velocityY;

    if (dinoY >= GROUND_Y) {
      dinoY = GROUND_Y;
      velocityY = 0;
      isJumping = false;
    }

    obstacleX -= gameSpeed;

    // ✅ Score aumenta más rápido
    score += 2;

    // ✅ Detectar múltiplos de 100
    int currentHundred = (score / 10) / 100;
    if (currentHundred > lastHundred) {
      lastHundred = currentHundred;
      scoreBlink = true;
      blinkStart = millis();
      // ✅ Sonido tipo "tu-nin" corto y limpio
      tone(BUZZER_PIN, 1500, 60);
      delay(70);
      tone(BUZZER_PIN, 2200, 80);
    }

    // ✅ Aumentar velocidad progresivamente
    if (millis() - lastSpeedIncrease > 5000) {
      gameSpeed++;
      lastSpeedIncrease = millis();
    }

  // ☁️ Movimiento y spawn múltiple de nubes
  if (!gameOver) {

    // Mover nubes activas
    for (int i = 0; i < MAX_CLOUDS; i++) {
      if (clouds[i].active) {
        clouds[i].x -= cloudSpeed;
        if (clouds[i].x < -CLOUD_1_W) {
          clouds[i].active = false;
        }
      }
    }

    // Spawn controlado
    if (millis() - lastCloudSpawn > nextCloudDelay) {

      // Contar activas
      int activeCount = 0;
      for (int i = 0; i < MAX_CLOUDS; i++)
        if (clouds[i].active) activeCount++;

      if (activeCount < MAX_CLOUDS) {

        // Buscar slot libre
        for (int i = 0; i < MAX_CLOUDS; i++) {
          if (!clouds[i].active) {

            clouds[i].active = true;
            clouds[i].x = SCREEN_W + random(0, 40);
            clouds[i].y = random(15, 70);

            break;
          }
        }

        // ✅ Delay normal aleatorio para todas
        nextCloudDelay = random(2000, 5000);
        lastCloudSpawn = millis();
      }
    }
  }

    // ✅ Si sale de pantalla → elegir nuevo cactus aleatorio
    if (obstacleX < -cactusTypes[currentCactus].width * cactusGroupSize) {

      // ✅ Pterodáctilo aparece después de 300 puntos reales
      if (score >= 3000) {

        // 25% probabilidad de que sea ptero
        if (random(0, 4) == 0) {
          currentCactus = 11;
        } else {
          currentCactus = random(0, 11);
        }

      } else {
        currentCactus = random(0, 11);
      }

      // ✅ Si es ptero → elegir altura UNA sola vez
      if (currentCactus == 11) {
        int heightMode = random(0, 3);
        if (heightMode == 0) pteroY = GROUND_Y - 60;
        else if (heightMode == 1) pteroY = GROUND_Y - 80;
        else pteroY = GROUND_Y - 100;
        cactusGroupSize = 1;
      } else if (currentCactus == 10) {
        // ✅ cactus_big_5 (doble ancho) SIEMPRE solo
        cactusGroupSize = 1;
      } else if (currentCactus < 6 && gameSpeed > 5) {
        // ✅ Cactus chicos: máximo 2 juntos
        cactusGroupSize = random(1, 3);  // 1 o 2
      } else {
        cactusGroupSize = 1;
      }

      // ✅ Gap dinámico estilo Chrome (escala mejor con velocidad)
      int baseGap = 140;
      int speedFactor = gameSpeed * 12;

      int minGap = baseGap + speedFactor;
      int maxGap = minGap + 120;

      obstacleGap = random(minGap, maxGap);

      obstacleX = SCREEN_W + obstacleGap;
    }

    // ✅ Colisión ajustada fina (hitbox más realista tipo Chrome)

    int totalGroupWidth = cactusGroupSize * cactusTypes[currentCactus].width + (cactusGroupSize - 1) * 4;

    // Reducimos un poco el hitbox horizontal (padding lateral)
    int hitboxLeft = obstacleX + 3;
    int hitboxRight = obstacleX + totalGroupWidth - 3;

    // ===== COLISIÓN DIFERENCIADA =====
    if (currentCactus == 11) {
      // ---- PTERODÁCTILO ----
      int pteroTop = pteroY + 5;
      int pteroBottom = pteroY + cactusTypes[currentCactus].height - 5;

      int dinoTop = isCrouching ? (GROUND_Y - DINO_CROUCH1_H + 5)
                                : (dinoY - DINO_H + 5);
      int dinoBottom = GROUND_Y - 5;

      if (DINO_X + DINO_W - 8 > hitboxLeft && DINO_X + 8 < hitboxRight && dinoBottom > pteroTop && dinoTop < pteroBottom) {

        gameOver = true;
        if (!deathSoundPlayed) {
          tone(BUZZER_PIN, 400, 300);
          deathSoundPlayed = true;
        }
      }

    } else {
      // ---- CACTUS ----
      int cactusTop = GROUND_Y - cactusTypes[currentCactus].height + 5;

      int dinoHeight = isCrouching ? DINO_CROUCH1_H : DINO_H;
      int dinoTop = isCrouching ? (GROUND_Y - dinoHeight + 5)
                                : (dinoY - dinoHeight + 5);
      int dinoBottom = isCrouching ? GROUND_Y : dinoY;

      // ✅ Colisión real por superposición vertical
      if (DINO_X + DINO_W - 5 > hitboxLeft &&
          DINO_X + 5 < hitboxRight &&
          dinoBottom > cactusTop &&
          dinoTop < GROUND_Y) {

        gameOver = true;
        if (!deathSoundPlayed) {
          tone(BUZZER_PIN, 400, 300);
          deathSoundPlayed = true;
        }
      }
    }
  } else {
    if (digitalRead(BTN_JUMP) == LOW) {
      delay(300);
      resetGame();
    }
  }

  frameBuffer.fillSprite(BG_COLOR);

  drawGround();

  // ☁️ Dibujar nubes activas
  for (int i = 0; i < MAX_CLOUDS; i++) {
    if (clouds[i].active) {
      drawSpriteTransparent(
        clouds[i].x,
        clouds[i].y,
        CLOUD_1_W,
        CLOUD_1_H,
        cloud_1);
    }
  }

  // 🌵 Dibujar cactus actual
  int cactusY;

  // Si es pterodáctilo (índice 11)
  if (currentCactus == 11) {

    // ✅ Solo animar si el juego está activo
    if (!gameOver && millis() - lastPteroAnim > 120) {
      pteroFlap = !pteroFlap;
      lastPteroAnim = millis();
    }

    cactusY = pteroY;

  } else {
    cactusY = GROUND_Y - cactusTypes[currentCactus].height;
  }

  // ✅ Si perdió → dibujar primero el dino
  if (gameOver) {
    drawDino();
  }

  // ✅ Dibujar agrupaciones (si perdió, esto vuelve a pintar el cactus encima)
  for (int i = 0; i < cactusGroupSize; i++) {

    int offsetX = obstacleX + i * (cactusTypes[currentCactus].width + 4);

    if (currentCactus == 11) {
      drawSpriteTransparent(
        offsetX,
        cactusY,
        PTERO_1_W,
        PTERO_1_H,
        (pteroFlap ? ptero_2 : ptero_1));
    } else {
      drawSpriteTransparent(
        offsetX,
        cactusY,
        cactusTypes[currentCactus].width,
        cactusTypes[currentCactus].height,
        cactusTypes[currentCactus].sprite);
    }
  }

  // ✅ Si NO perdió → dino encima normalmente
  if (!gameOver) {
    drawDino();
  }

  // ✅ Mostrar High Score y Score estilo Chrome (lado derecho, 0000)
  frameBuffer.setTextSize(2);

  char buffer[6];

  // ✅ Blink cuando pasa múltiplo de 100
  bool visible = true;

  if (scoreBlink) {
    if ((millis() - blinkStart) < 800) {
      visible = ((millis() / 100) % 2 == 0);
    } else {
      scoreBlink = false;
    }
  }

  if (visible) {
    frameBuffer.setTextColor(GAME_COLOR);
    sprintf(buffer, "%04d", score / 10);
    frameBuffer.setCursor(SCREEN_W - 50, 10);
    frameBuffer.print(buffer);
  }

  // ✅ Mostrar HI solo después de la primera derrota
  if (highScore > 0) {
    sprintf(buffer, "%04d", highScore / 10);
    frameBuffer.setCursor(SCREEN_W - 146, 10);  //para darle mas distancia entre los scores: Hi 
    frameBuffer.print("HI ");
    frameBuffer.print(buffer);
  }

  if (gameOver) {
    frameBuffer.setTextSize(3);
    frameBuffer.setCursor(60, 40);
    frameBuffer.print("GAME OVER");
  }

  frameBuffer.pushSprite(0, 0);  // ✅ dibuja todo junto (sin flicker)

  delay(1);
}
