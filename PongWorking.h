// FULL PONG GAME: ESP32 + ST7735 TFT + 2 Joysticks (TFT_eSPI + Sprite Buffer)
// All features: Round ball (r=3), 10-pt game over, +10% speed every 10s (serve + play)
// Smooth anti-flicker via TFT_eSprite (full-screen buffer)
// Joysticks: Y-axis vertical control with deadzone for stability
// SPI at 5MHz (your config) for buttery motion

#include <TFT_eSPI.h>  // Configured in User_Setup.h (ST7735_BLACKTAB, 5MHz)

// Joystick Pins (Y for vertical)
const int joy1_Y = 12;   // Left paddle
const int joy2_Y = 39;   // Right paddle

// Screen dimensions (landscape)
#define SCREEN_WIDTH  160
#define SCREEN_HEIGHT 128

// Game constants
#define PADDLE_WIDTH 4
#define PADDLE_HEIGHT 24
#define BALL_RADIUS 3  // Round ball (diameter 6)
#define PADDLE_MARGIN 5
#define WINNING_SCORE 5

// Speed ramp-up
const float SPEED_INCREASE = 1.05f;

// Game variables
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);  // Anti-flicker buffer

// Ball (center pos, float for subpixel)
float ballX = (float)SCREEN_WIDTH / 2.0f;
float ballY = (float)SCREEN_HEIGHT / 2.0f;
float ballVelX = 0.0f;
float ballVelY = 0.0f;

// Serve speeds (ramped)
float currentServeVX = 6.0f;
float currentServeVY = 3.0f;

// Paddles
int paddle1Y = SCREEN_HEIGHT / 2 - PADDLE_HEIGHT / 2;
int paddle2Y = SCREEN_HEIGHT / 2 - PADDLE_HEIGHT / 2;

// Score
int score1 = 0;
int score2 = 0;

// Timing
unsigned long gameStartTime = 0;
int speedLevel = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  tft.init();
  tft.setRotation(3);  // Landscape 160x128
  tft.fillScreen(TFT_BLACK);

  // Init sprite buffer
  sprite.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);
  sprite.fillSprite(TFT_BLACK);

  gameStartTime = millis();
  resetBall();

  Serial.println("=== FULL PONG (TFT_eSPI + Sprite) ===");
  Serial.println("Left JS Y: Left Paddle | Right JS Y: Right Paddle");
  Serial.println("Deadzone: Neutral center | Tilt extremes to move");
  Serial.println("Speed ramps +10% every 10s | Game over at 10 pts");
}

void loop() {
  // Joystick reads with deadzone (1000-3000 = no move)
  int joy1 = analogRead(joy1_Y);  // 0-4095, ~2048 center
  int joy2 = analogRead(joy2_Y);

  // Left paddle (up if >3200, down if <800)
  if (joy1 > 3200) {
    paddle1Y = max(0, paddle1Y - 3);
  } else if (joy1 < 800) {
    paddle1Y = min(SCREEN_HEIGHT - PADDLE_HEIGHT, paddle1Y + 3);
  }

  // Right paddle (same)
  if (joy2 > 3200) {
    paddle2Y = max(0, paddle2Y - 3);
  } else if (joy2 < 800) {
    paddle2Y = min(SCREEN_HEIGHT - PADDLE_HEIGHT, paddle2Y + 3);
  }

  // Speed ramp: +10% every 10s (affects current vel + serves)
  unsigned long now = millis();
  unsigned long elapsed = now - gameStartTime;
  int newLevel = elapsed / 5000UL;
  if (newLevel > speedLevel) {
    int delta = newLevel - speedLevel;
    for (int i = 0; i < delta; i++) {
      ballVelX *= SPEED_INCREASE;
      ballVelY *= SPEED_INCREASE;
      currentServeVX *= SPEED_INCREASE;
      currentServeVY *= SPEED_INCREASE;
    }
    speedLevel = newLevel;
    Serial.println("Speed up! Level: " + String(speedLevel) + " (x" + String(pow(SPEED_INCREASE, speedLevel)) + ")");
  }

  // Update ball
  ballX += ballVelX;
  ballY += ballVelY;

  // Top/bottom bounce
  if (ballY - BALL_RADIUS <= 0.0f) {
    ballVelY = -ballVelY;
    ballY = (float)BALL_RADIUS;
  }
  if (ballY + BALL_RADIUS >= (float)SCREEN_HEIGHT) {
    ballVelY = -ballVelY;
    ballY = (float)SCREEN_HEIGHT - (float)BALL_RADIUS;
  }

  // Left paddle collision (circle-rect)
  int leftPaddleX = PADDLE_MARGIN;
  bool leftXOverlap = (ballX + BALL_RADIUS > (float)leftPaddleX && ballX - BALL_RADIUS < (float)(leftPaddleX + PADDLE_WIDTH));
  bool leftYOverlap = (ballY + BALL_RADIUS > (float)paddle1Y && ballY - BALL_RADIUS < (float)(paddle1Y + PADDLE_HEIGHT));
  if (leftXOverlap && leftYOverlap) {
    ballVelX = -ballVelX;
    ballX = (float)(leftPaddleX + PADDLE_WIDTH) + (float)BALL_RADIUS;
    float paddleCenter = (float)paddle1Y + (float)PADDLE_HEIGHT / 2.0f;
    ballVelY += (ballY - paddleCenter) / 10.0f;  // Spin
  }

  // Right paddle collision
  int rightPaddleX = SCREEN_WIDTH - PADDLE_MARGIN - PADDLE_WIDTH;
  bool rightXOverlap = (ballX + BALL_RADIUS > (float)rightPaddleX && ballX - BALL_RADIUS < (float)(rightPaddleX + PADDLE_WIDTH));
  bool rightYOverlap = (ballY + BALL_RADIUS > (float)paddle2Y && ballY - BALL_RADIUS < (float)(paddle2Y + PADDLE_HEIGHT));
  if (rightXOverlap && rightYOverlap) {
    ballVelX = -ballVelX;
    ballX = (float)rightPaddleX - (float)BALL_RADIUS;
    float paddleCenter = (float)paddle2Y + (float)PADDLE_HEIGHT / 2.0f;
    ballVelY += (ballY - paddleCenter) / 10.0f;  // Spin
  }

  // Score (out of bounds)
  if (ballX - BALL_RADIUS < 0.0f) {
    score2++;
    resetBall();
    Serial.println("P2 scores! " + String(score1) + "-" + String(score2));
  }
  if (ballX + BALL_RADIUS > (float)SCREEN_WIDTH) {
    score1++;
    resetBall();
    Serial.println("P1 scores! " + String(score1) + "-" + String(score2));
  }

  // Game over
  if (score1 >= WINNING_SCORE || score2 >= WINNING_SCORE) {
    drawGameOver();
    delay(3000);
    // New game reset
    score1 = score2 = 0;
    speedLevel = 0;
    currentServeVX = 2.0f;
    currentServeVY = 1.0f;
    gameStartTime = millis();
    resetBall();
    paddle1Y = paddle2Y = SCREEN_HEIGHT / 2 - PADDLE_HEIGHT / 2;
    sprite.fillSprite(TFT_BLACK);
    sprite.pushSprite(0, 0);
  }

  // Draw to sprite (off-screen, no flicker)
  drawGame();

  delay(30);  // ~33 FPS - Smooth at 5MHz
}

void resetBall() {
  ballX = (float)SCREEN_WIDTH / 2.0f;
  ballY = (float)SCREEN_HEIGHT / 2.0f;
  int dirX = (random(0, 2) == 0) ? 1 : -1;
  int dirY = (random(0, 2) == 0) ? 1 : -1;
  ballVelX = dirX * currentServeVX;
  ballVelY = dirY * currentServeVY;
}

void drawGame() {
  // Clear buffer
  sprite.fillSprite(TFT_BLACK);

  // Center line (dotted)
  for (int y = 0; y < SCREEN_HEIGHT; y += 4) {
    sprite.drawPixel(SCREEN_WIDTH / 2, y, TFT_WHITE);
  }

  // Left paddle (cyan)
  sprite.fillRect(PADDLE_MARGIN, paddle1Y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_CYAN);

  // Right paddle (magenta)
  sprite.fillRect(SCREEN_WIDTH - PADDLE_MARGIN - PADDLE_WIDTH, paddle2Y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_MAGENTA);

  // Ball (round, white; round to pixel)
  int drawBallX = (int)(ballX + 0.5f);
  int drawBallY = (int)(ballY + 0.5f);
  sprite.fillCircle(drawBallX, drawBallY, BALL_RADIUS, TFT_WHITE);

  // Scores
  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(1);
  sprite.setCursor(30, 5);
  sprite.print("P1:");
  sprite.println(score1);

  sprite.setCursor(115, 5);
  sprite.print("P2:");
  sprite.println(score2);

  // Push to screen (single smooth burst)
  sprite.pushSprite(0, 0);
}

void drawGameOver() {
  // Draw to main TFT (no sprite for overlay)
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(30, 30);
  tft.print("GAME OVER");
  int winner = (score1 >= WINNING_SCORE) ? 1 : 2;
  tft.setCursor(40, 50);
  tft.print("P");
  tft.print(winner);
  tft.print(" WINS!");
  tft.setTextSize(1);
  tft.setCursor(20, 75);
  tft.print("Final: P1 ");
  tft.print(score1);
  tft.print(" - P2 ");
  tft.println(score2);
  tft.setCursor(35, 90);
  tft.print("New game...");
}