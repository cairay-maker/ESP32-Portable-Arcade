// ============= SPACE SHOOTER VARIABLES =============
#define PLAYER_WIDTH 8
#define PLAYER_HEIGHT 8
#define ENEMY_WIDTH 6
#define ENEMY_HEIGHT 6
#define BULLET_SIZE 2
#define MAX_ENEMIES 5
#define MAX_BULLETS 10

int playerX = 80;  // 160 / 2
int playerY = 113; // 128 - 15
int shooterScore = 0;

struct Bullet {
  int x;
  int y;
  bool active;
};

struct Enemy {
  int x;
  int y;
  bool active;
};

Bullet bullets[MAX_BULLETS];
Enemy enemies[MAX_ENEMIES];
unsigned long lastShot = 0;
unsigned long lastEnemySpawn = 0;// GAME MENU + PONG + FLAPPY BIRD
// Use 5-Button Keyboard: UP/DOWN to select game, SELECT to start
// Left JS Y: Speed control, Right JS Y: Flap control

#include <TFT_eSPI.h>

// Pins
const int joy1_X = 36;    // Left JS X
const int joy1_Y = 12;    // Left JS Y
const int joy2_Y = 39;    // Right JS Y
const int keyboardPin = 34;

// Screen
#define SCREEN_WIDTH  160
#define SCREEN_HEIGHT 128

// Game states
enum GameState { MENU, PONG, FLAPPY, SHOOTER };
GameState currentGame = MENU;

// Menu variables
int selectedGame = 0;
const char* gameNames[] = {"PONG", "FLAPPY BIRD", "SPACE SHOOTER"};
const int numGames = 3;

// TFT
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);

// ============= PONG VARIABLES =============
#define PADDLE_WIDTH 4
#define PADDLE_HEIGHT 24
#define BALL_RADIUS 3
#define PADDLE_MARGIN 5
#define WINNING_SCORE 10

float pongBallX, pongBallY, pongBallVelX, pongBallVelY;
int pongPaddle1Y, pongPaddle2Y;
int pongScore1 = 0, pongScore2 = 0;
float pongServeVX = 3.0f, pongServeVY = 2.0f;

// ============= FLAPPY BIRD VARIABLES =============
#define BIRD_SIZE 6
#define PIPE_WIDTH 20
#define PIPE_GAP 60  // HUGE gap - easy to pass through
#define MAX_PIPES 2  // Fewer pipes

float birdY, birdVelY;
int birdX = 20;
int flappyScore = 0;
unsigned long flappyLastFlap = 0;
float pipeSpeed = 1.0f;  // Pipe speed multiplier
unsigned long flappyStartTime = 0;
int lastSpeedLevel = 0;

struct Pipe {
  int x;
  int gapY;
  bool passed;
};
Pipe pipes[MAX_PIPES];

// ============= SNAKE VARIABLES =============
#define GRID_SIZE 8  // 8x8 pixel grid
#define GRID_WIDTH (SCREEN_WIDTH / GRID_SIZE)
#define GRID_HEIGHT (SCREEN_HEIGHT / GRID_SIZE)
#define MAX_SNAKE 100

struct SnakeSegment {
  int x;
  int y;
};

SnakeSegment snakeBody[MAX_SNAKE];
int snakeLength = 3;
int snakeX = GRID_WIDTH / 2;
int snakeY = GRID_HEIGHT / 2;
int snakeDirX = 1, snakeDirY = 0;
int nextDirX = 1, nextDirY = 0;
int foodX, foodY;
int snakeGameScore = 0;
unsigned long lastMoveTime = 0;
int snakeMoveDelay = 150;  // ms between moves

void setup() {
  Serial.begin(115200);
  delay(500);

  tft.init();
  tft.setRotation(3);
  tft.fillScreen(TFT_BLACK);

  sprite.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);
  sprite.fillSprite(TFT_BLACK);

  Serial.println("=== GAME MENU ===");
  Serial.println("UP/DOWN: Select | SELECT: Play");
  
  drawMenu();
}

void loop() {
  // Read keyboard
  int kb = analogRead(keyboardPin);
  String keyName = "NONE";
  
  if      (kb > 4000)              keyName = "LEFT";
  else if (kb > 3200 && kb < 3700) keyName = "UP";
  else if (kb > 2500 && kb < 2900) keyName = "DOWN";
  else if (kb > 1800 && kb < 2150) keyName = "RIGHT";
  else if (kb > 600 && kb < 1000)  keyName = "SELECT";

  static String lastKey = "";
  if (keyName != "NONE" && keyName != lastKey) {
    if (currentGame == MENU) {
      if (keyName == "UP") {
        selectedGame = (selectedGame - 1 + numGames) % numGames;
        drawMenu();
      } else if (keyName == "DOWN") {
        selectedGame = (selectedGame + 1) % numGames;
        drawMenu();
      } else if (keyName == "SELECT") {
        startGame(selectedGame);
      }
    } else {
      // In any game - SELECT quits to menu
      if (keyName == "SELECT") {
        currentGame = MENU;
        selectedGame = 0;
        drawMenu();
      }
    }
  }
  lastKey = (keyName != "NONE") ? keyName : "";

  // Update and draw current game
  if (currentGame == PONG) {
    updatePong();
    drawPong();
  } else if (currentGame == FLAPPY) {
    updateFlappy();
    drawFlappy();
  } else if (currentGame == SHOOTER) {
    updateShooter();
    drawShooter();
  }

  delay(30);
}

// ============= MENU =============
void drawMenu() {
  sprite.fillSprite(TFT_BLACK);
  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(2);
  sprite.setCursor(35, 20);
  sprite.println("GAME MENU");

  sprite.setTextSize(1);
  for (int i = 0; i < numGames; i++) {
    sprite.setCursor(40, 50 + i * 20);
    if (i == selectedGame) {
      sprite.setTextColor(TFT_YELLOW);
      sprite.print("> ");
    } else {
      sprite.setTextColor(TFT_WHITE);
      sprite.print("  ");
    }
    sprite.println(gameNames[i]);
  }

  sprite.setTextColor(TFT_CYAN);
  sprite.setCursor(20, 110);
  sprite.println("UP/DOWN: Select");

  sprite.pushSprite(0, 0);
}

void startGame(int gameIndex) {
  if (gameIndex == 0) {
    currentGame = PONG;
    initPong();
  } else if (gameIndex == 1) {
    currentGame = FLAPPY;
    initFlappy();
  } else if (gameIndex == 2) {
    currentGame = SHOOTER;
    initShooter();
  }
}

// ============= PONG =============
void initPong() {
  pongScore1 = pongScore2 = 0;
  pongPaddle1Y = pongPaddle2Y = SCREEN_HEIGHT / 2 - PADDLE_HEIGHT / 2;
  resetPongBall();
  Serial.println("Starting PONG...");
}

void resetPongBall() {
  pongBallX = (float)SCREEN_WIDTH / 2.0f;
  pongBallY = (float)SCREEN_HEIGHT / 2.0f;
  int dirX = (random(0, 2) == 0) ? 1 : -1;
  int dirY = (random(0, 2) == 0) ? 1 : -1;
  pongBallVelX = dirX * pongServeVX;
  pongBallVelY = dirY * pongServeVY;
}

void updatePong() {
  int joy1 = analogRead(joy1_Y);
  int joy2 = analogRead(joy2_Y);

  // Left paddle (joy1 Y)
  if (joy1 > 3200) pongPaddle1Y = max(0, pongPaddle1Y - 3);
  else if (joy1 < 800) pongPaddle1Y = min(SCREEN_HEIGHT - PADDLE_HEIGHT, pongPaddle1Y + 3);

  // Right paddle (joy2 Y)
  if (joy2 > 3200) pongPaddle2Y = max(0, pongPaddle2Y - 3);
  else if (joy2 < 800) pongPaddle2Y = min(SCREEN_HEIGHT - PADDLE_HEIGHT, pongPaddle2Y + 3);

  pongBallX += pongBallVelX;
  pongBallY += pongBallVelY;

  // Bounce top/bottom
  if (pongBallY - BALL_RADIUS <= 0.0f) {
    pongBallVelY = -pongBallVelY;
    pongBallY = (float)BALL_RADIUS;
  }
  if (pongBallY + BALL_RADIUS >= (float)SCREEN_HEIGHT) {
    pongBallVelY = -pongBallVelY;
    pongBallY = (float)SCREEN_HEIGHT - (float)BALL_RADIUS;
  }

  // Left paddle collision
  int leftPaddleX = PADDLE_MARGIN;
  if (pongBallX + BALL_RADIUS > (float)leftPaddleX && pongBallX - BALL_RADIUS < (float)(leftPaddleX + PADDLE_WIDTH) &&
      pongBallY + BALL_RADIUS > (float)pongPaddle1Y && pongBallY - BALL_RADIUS < (float)(pongPaddle1Y + PADDLE_HEIGHT)) {
    pongBallVelX = -pongBallVelX;
    pongBallX = (float)(leftPaddleX + PADDLE_WIDTH) + (float)BALL_RADIUS;
  }

  // Right paddle collision
  int rightPaddleX = SCREEN_WIDTH - PADDLE_MARGIN - PADDLE_WIDTH;
  if (pongBallX + BALL_RADIUS > (float)rightPaddleX && pongBallX - BALL_RADIUS < (float)(rightPaddleX + PADDLE_WIDTH) &&
      pongBallY + BALL_RADIUS > (float)pongPaddle2Y && pongBallY - BALL_RADIUS < (float)(pongPaddle2Y + PADDLE_HEIGHT)) {
    pongBallVelX = -pongBallVelX;
    pongBallX = (float)rightPaddleX - (float)BALL_RADIUS;
  }

  // Score
  if (pongBallX - BALL_RADIUS < 0.0f) {
    pongScore2++;
    resetPongBall();
  }
  if (pongBallX + BALL_RADIUS > (float)SCREEN_WIDTH) {
    pongScore1++;
    resetPongBall();
  }

  // Game over
  if (pongScore1 >= WINNING_SCORE || pongScore2 >= WINNING_SCORE) {
    drawPongGameOver();
    delay(2000);
    currentGame = MENU;
    selectedGame = 0;
    drawMenu();
  }
}

void drawPong() {
  sprite.fillSprite(TFT_BLACK);

  // Center line
  for (int y = 0; y < SCREEN_HEIGHT; y += 4) {
    sprite.drawPixel(SCREEN_WIDTH / 2, y, TFT_WHITE);
  }

  // Paddles
  sprite.fillRect(PADDLE_MARGIN, pongPaddle1Y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_CYAN);
  sprite.fillRect(SCREEN_WIDTH - PADDLE_MARGIN - PADDLE_WIDTH, pongPaddle2Y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_MAGENTA);

  // Ball
  sprite.fillCircle((int)pongBallX, (int)pongBallY, BALL_RADIUS, TFT_WHITE);

  // Score
  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(1);
  sprite.setCursor(30, 5);
  sprite.print("P1:");
  sprite.println(pongScore1);
  sprite.setCursor(115, 5);
  sprite.print("P2:");
  sprite.println(pongScore2);

  sprite.pushSprite(0, 0);
}

void drawPongGameOver() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(30, 30);
  tft.print("PONG OVER");
  int winner = (pongScore1 >= WINNING_SCORE) ? 1 : 2;
  tft.setCursor(40, 55);
  tft.print("P");
  tft.print(winner);
  tft.print(" WINS!");
  tft.setTextSize(1);
  tft.setCursor(20, 80);
  tft.print("Back to menu...");
}

// ============= FLAPPY BIRD =============
void initFlappy() {
  birdY = SCREEN_HEIGHT / 2.0f;
  birdVelY = 0.0f;
  flappyScore = 0;
  flappyLastFlap = 0;
  for (int i = 0; i < MAX_PIPES; i++) {
    pipes[i].x = SCREEN_WIDTH + i * 60;
    pipes[i].gapY = random(20, SCREEN_HEIGHT - PIPE_GAP - 20);
    pipes[i].passed = false;
  }
  Serial.println("Starting FLAPPY BIRD...");
}

void updateFlappy() {
  int joy2_y = analogRead(joy2_Y);

  // Speed ramp: increase by 1.1x every 5 seconds
  unsigned long elapsed = millis() - flappyStartTime;
  int currentLevel = elapsed / 5000;  // New level every 5 seconds
  if (currentLevel > lastSpeedLevel) {
    pipeSpeed *= 1.1f;
    lastSpeedLevel = currentLevel;
    Serial.print("Speed up! Pipe speed: ");
    Serial.println(pipeSpeed);
  }

  // Apply gravity always
  birdVelY += 0.2f;  // Gravity pulls down

  // Joystick control - overrides gravity when pushed
  if (joy2_y > 3200) {
    // UP - move bird up, counteract gravity
    birdVelY = -2.5f;
  } else if (joy2_y < 800) {
    // DOWN - accelerate downward
    birdVelY = 2.5f;
  }
  // CENTER - only gravity applies (bird falls naturally)

  birdY += birdVelY;

  // Boundary check
  if (birdY - BIRD_SIZE < 0) birdY = (float)BIRD_SIZE;
  if (birdY + BIRD_SIZE > SCREEN_HEIGHT) {
    endFlappy();
    return;
  }

  // Update pipes
  for (int i = 0; i < MAX_PIPES; i++) {
    pipes[i].x -= (int)(1 * pipeSpeed);  // Apply speed multiplier

    // Respawn pipe further away
    if (pipes[i].x < -PIPE_WIDTH) {
      pipes[i].x = SCREEN_WIDTH + 40;  // More spacing
      pipes[i].gapY = random(10, SCREEN_HEIGHT - PIPE_GAP - 10);
      pipes[i].passed = false;
    }

    // Score when passing
    if (pipes[i].x == birdX && !pipes[i].passed) {
      flappyScore++;
      pipes[i].passed = true;
    }

    // Collision detection - generous hitbox
    if (birdX + BIRD_SIZE > pipes[i].x && birdX - BIRD_SIZE < pipes[i].x + PIPE_WIDTH) {
      if (birdY - BIRD_SIZE < pipes[i].gapY || birdY + BIRD_SIZE > pipes[i].gapY + PIPE_GAP) {
        endFlappy();
        return;
      }
    }
  }
}

void endFlappy() {
  drawFlappyGameOver();
  delay(2000);
  currentGame = MENU;
  selectedGame = 1;
  drawMenu();
}

void drawFlappy() {
  sprite.fillSprite(TFT_BLACK);

  // Draw pipes
  for (int i = 0; i < MAX_PIPES; i++) {
    sprite.fillRect(pipes[i].x, 0, PIPE_WIDTH, pipes[i].gapY, TFT_GREEN);
    sprite.fillRect(pipes[i].x, pipes[i].gapY + PIPE_GAP, PIPE_WIDTH, SCREEN_HEIGHT - pipes[i].gapY - PIPE_GAP, TFT_GREEN);
  }

  // Draw bird
  sprite.fillCircle(birdX, (int)birdY, BIRD_SIZE, TFT_YELLOW);

  // Draw score
  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(1);
  sprite.setCursor(5, 5);
  sprite.print("Score: ");
  sprite.println(flappyScore);

  sprite.pushSprite(0, 0);
}

void drawFlappyGameOver() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(25, 30);
  tft.print("GAME OVER");
  tft.setTextSize(1);
  tft.setCursor(35, 55);
  tft.print("Score: ");
  tft.println(flappyScore);
  tft.setCursor(20, 80);
  tft.print("Back to menu...");
}

// ============= SPACE SHOOTER =============
void initShooter() {
  playerX = SCREEN_WIDTH / 2 - PLAYER_WIDTH / 2;
  playerY = SCREEN_HEIGHT - 15;
  shooterScore = 0;
  lastShot = millis();
  lastEnemySpawn = millis();

  for (int i = 0; i < MAX_BULLETS; i++) {
    bullets[i].active = false;
  }

  for (int i = 0; i < MAX_ENEMIES; i++) {
    enemies[i].active = false;
  }

  Serial.println("Starting SPACE SHOOTER...");
}

void updateShooter() {
  int joy1_x = analogRead(joy1_X);

  // Player movement (LEFT/RIGHT with joystick X)
  if (joy1_x < 1500) {
    playerX = max(0, playerX - 2);
  } else if (joy1_x > 2500) {
    playerX = min(SCREEN_WIDTH - PLAYER_WIDTH, playerX + 2);
  }

  // Shooting (keyboard UP or joystick UP)
  int joy1_y = analogRead(joy1_Y);
  if (joy1_y > 3200) {
    if (millis() - lastShot > 150) {  // Shot cooldown
      for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
          bullets[i].x = playerX + PLAYER_WIDTH / 2 - BULLET_SIZE / 2;
          bullets[i].y = playerY - 5;
          bullets[i].active = true;
          lastShot = millis();
          break;
        }
      }
    }
  }

  // Spawn enemies
  if (millis() - lastEnemySpawn > 1000) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
      if (!enemies[i].active) {
        enemies[i].x = random(0, SCREEN_WIDTH - ENEMY_WIDTH);
        enemies[i].y = -ENEMY_HEIGHT;
        enemies[i].active = true;
        break;
      }
    }
    lastEnemySpawn = millis();
  }

  // Update bullets
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active) {
      bullets[i].y -= 3;

      if (bullets[i].y < 0) {
        bullets[i].active = false;
      }

      // Check collision with enemies
      for (int j = 0; j < MAX_ENEMIES; j++) {
        if (enemies[j].active &&
            bullets[i].x < enemies[j].x + ENEMY_WIDTH &&
            bullets[i].x + BULLET_SIZE > enemies[j].x &&
            bullets[i].y < enemies[j].y + ENEMY_HEIGHT &&
            bullets[i].y + BULLET_SIZE > enemies[j].y) {
          bullets[i].active = false;
          enemies[j].active = false;
          shooterScore += 10;
        }
      }
    }
  }

  // Update enemies
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      enemies[i].y += 1;

      // Check collision with player - END GAME
      if (enemies[i].x < playerX + PLAYER_WIDTH &&
          enemies[i].x + ENEMY_WIDTH > playerX &&
          enemies[i].y < playerY + PLAYER_HEIGHT &&
          enemies[i].y + ENEMY_HEIGHT > playerY) {
        endShooter();
        return;
      }

      // Remove off-screen
      if (enemies[i].y > SCREEN_HEIGHT) {
        enemies[i].active = false;
      }
    }
  }
}

void drawShooter() {
  sprite.fillSprite(TFT_BLACK);

  // Draw player (cyan)
  sprite.fillRect(playerX, playerY, PLAYER_WIDTH, PLAYER_HEIGHT, TFT_CYAN);

  // Draw bullets (white)
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (bullets[i].active) {
      sprite.fillRect(bullets[i].x, bullets[i].y, BULLET_SIZE, BULLET_SIZE, TFT_WHITE);
    }
  }

  // Draw enemies (red)
  for (int i = 0; i < MAX_ENEMIES; i++) {
    if (enemies[i].active) {
      sprite.fillRect(enemies[i].x, enemies[i].y, ENEMY_WIDTH, ENEMY_HEIGHT, TFT_RED);
    }
  }

  // Draw score
  sprite.setTextColor(TFT_WHITE);
  sprite.setTextSize(1);
  sprite.setCursor(5, 5);
  sprite.print("Score: ");
  sprite.println(shooterScore);

  sprite.pushSprite(0, 0);
}

void endShooter() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(25, 30);
  tft.print("GAME OVER");
  tft.setTextSize(1);
  tft.setCursor(35, 55);
  tft.print("Score: ");
  tft.println(shooterScore);
  tft.setCursor(20, 80);
  tft.print("Back to menu...");
  delay(2000);
  currentGame = MENU;
  selectedGame = 2;
  drawMenu();
}