#include <Wire.h>
#include <U8g2lib.h>
#include <math.h>

U8G2_SH1106_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0);

#define BTN_UP      2
#define BTN_DOWN    3
#define BTN_SELECT  4
#define BTN_BACK    5
#define BUZZER      6
#define SIG_IN      A0
#define SIG_OUT     9

int menuIndex = 0;
const int totalMenus = 8;
int msgIndex = 0;
const char* messages[] = {"HELP", "WATER", "MEDICINE", "OK"};
const int totalMessages = 4; 
int counter = 0;
bool alarmState = false;

// Scope + Modulation
int scopeMode = 0;
bool freezeWave = false;

// Signal Generator
int genMode = 0; // 0=Square, 1=Triangle, 2=SineLike
bool genState = false;

// Utility Functions
bool pressed(int pin) {
    if (digitalRead(pin) == LOW) {
        delay(20);
        if (digitalRead(pin) == LOW) {
            while (digitalRead(pin) == LOW);
            delay(20);
            return true;
        }
    }
    return false;
}

void beep(int t = 60) {
    digitalWrite(BUZZER, HIGH);
    delay(t);
    digitalWrite(BUZZER, LOW);
}

%--- Menu Layout Definition ---
void drawMenu() {
    u8g2.firstPage();
    do {
        u8g2.setFont(u8g2_font_5x7_tr);
        u8g2.drawStr(0, 10, "SMART CONSOLE");
        u8g2.drawLine(0, 12, 127, 12);
        
        if (menuIndex <= 3) {
            u8g2.drawStr(0, 20, menuIndex == 0 ? "> Communication" : "  Communication");
            u8g2.drawStr(0, 30, menuIndex == 1 ? "> Reaction"      : "  Reaction");
            u8g2.drawStr(0, 40, menuIndex == 2 ? "> Quiz Buzzer"   : "  Quiz Buzzer");
            u8g2.drawStr(0, 50, menuIndex == 3 ? "> Counter"       : "  Counter");
            u8g2.drawStr(0, 60, "More...");
        }
        else if (menuIndex <= 6) {
            u8g2.drawStr(0, 20, menuIndex == 4 ? "> Alarm"        : "  Alarm");
            u8g2.drawStr(0, 30, menuIndex == 5 ? "> Scope+Mod"    : "  Scope+Mod");
            u8g2.drawStr(0, 40, menuIndex == 6 ? "> Signal Gen"   : "  Signal Gen");
            u8g2.drawStr(0, 60, "More...");
        }
        else {
            u8g2.drawStr(0, 20, menuIndex == 7 ? "> Snake Game"   : "  Snake Game");
            u8g2.drawStr(0, 60, "UP/DOWN Navigate");
        }
    } while (u8g2.nextPage());
}

%--- Communication Mode ---
void communicationMode() {
    while (1) {
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(0, 10, "COMMUNICATION");
            u8g2.drawLine(0, 12, 127, 12);
            for (int i = 0; i < totalMessages; i++) {
                int y = 24 + (i * 10);
                if (i == msgIndex) u8g2.drawStr(0, y, ">");
                u8g2.drawStr(10, y, messages[i]);
            }
        } while (u8g2.nextPage());

        if (pressed(BTN_UP)) {
            msgIndex--;
            if (msgIndex < 0) msgIndex = totalMessages - 1;
            beep();
        }
        if (pressed(BTN_DOWN)) {
            msgIndex++;
            if (msgIndex >= totalMessages) msgIndex = 0;
            beep();
        }
        if (pressed(BTN_SELECT)) {
            beep();
            u8g2.firstPage();
            do {
                u8g2.setFont(u8g2_font_5x7_tr);
                u8g2.drawStr(0, 12, "MESSAGE SENT");
                u8g2.drawLine(0, 15, 127, 15);
                u8g2.setFont(u8g2_font_ncenB08_tr);
                u8g2.drawStr(15, 45, messages[msgIndex]);
            } while (u8g2.nextPage());
            beep(120);
            delay(1200);
        }
        if (pressed(BTN_BACK)) {
            beep();
            return;
        }
    }
}

%--- Reaction Timer Mode ---
void reactionMode() {
    while (1) {
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(0, 12, "REACTION TIMER");
            u8g2.drawLine(0, 15, 127, 15);
            u8g2.drawStr(0, 32, "SELECT: Start");
            u8g2.drawStr(0, 50, "BACK: Exit");
        } while (u8g2.nextPage());

        if (pressed(BTN_BACK)) {
            beep();
            return;
        }
        if (pressed(BTN_SELECT)) {
            beep();
            u8g2.firstPage();
            do {
                u8g2.setFont(u8g2_font_ncenB08_tr);
                u8g2.drawStr(35, 35, "WAIT...");
            } while (u8g2.nextPage());
            
            delay(random(2000, 5000));
            
            u8g2.firstPage();
            do {
                u8g2.setFont(u8g2_font_ncenB08_tr);
                u8g2.drawStr(35, 35, "PRESS!");
            } while (u8g2.nextPage());
            beep();
            
            unsigned long startTime = millis();
            while (digitalRead(BTN_SELECT) == HIGH) {
                if (digitalRead(BTN_BACK) == LOW) return;
            }
            unsigned long reaction = millis() - startTime;
            beep();
            
            char buf[20];
            sprintf(buf, "%lu ms", reaction);
            u8g2.firstPage();
            do {
                u8g2.setFont(u8g2_font_5x7_tr);
                u8g2.drawStr(0, 15, "Reaction Time:");
                u8g2.setFont(u8g2_font_ncenB08_tr);
                u8g2.drawStr(20, 42, buf);
            } while (u8g2.nextPage());
            delay(2000);
        }
    }
}

%--- Quiz Buzzer Mode ---
void quizMode() {
    while (1) {
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(0, 12, "QUIZ BUZZER");
            u8g2.drawLine(0, 15, 127, 15);
            u8g2.drawStr(0, 28, "Press any button");
            u8g2.drawStr(0, 40, "UP/DOWN/SEL/BACK");
            u8g2.drawStr(0, 58, "BACK: hold to exit");
        } while (u8g2.nextPage());

        int winner = 0;
        while (winner == 0) {
            if (digitalRead(BTN_UP) == LOW) winner = 1;
            if (digitalRead(BTN_DOWN) == LOW) winner = 2;
            if (digitalRead(BTN_SELECT) == LOW) winner = 3;
            if (digitalRead(BTN_BACK) == LOW) {
                delay(600);
                if (digitalRead(BTN_BACK) == LOW) return;
                winner = 4;
            }
        }
        beep(150);
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_ncenB08_tr);
            if (winner == 1) u8g2.drawStr(20, 35, "UP FIRST");
            if (winner == 2) u8g2.drawStr(10, 35, "DOWN FIRST");
            if (winner == 3) u8g2.drawStr(10, 35, "SELECT FIRST");
            if (winner == 4) u8g2.drawStr(15, 35, "BACK FIRST");
        } while (u8g2.nextPage());
        delay(1500);
    }
}

%--- Digital Counter Mode ---
void counterMode() {
    while (1) {
        char buf[12];
        sprintf(buf, "%d", counter);
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(0, 12, "COUNTER");
            u8g2.drawLine(0, 15, 127, 15);
            u8g2.drawStr(0, 28, "UP=+1 | DOWN=-1");
            u8g2.drawStr(0, 58, "BACK: Exit");
            u8g2.setFont(u8g2_font_ncenB14_tr);
            u8g2.drawStr(45, 48, buf);
        } while (u8g2.nextPage());

        if (pressed(BTN_UP)) {
            counter++;
            beep();
        }
        if (pressed(BTN_DOWN)) {
            counter--;
            beep();
        }
        if (pressed(BTN_BACK)) {
            beep();
            return;
        }
    }
}

%--- Alarm Activation Mode ---
void alarmMode() {
    while (1) {
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(0, 12, "ALARM MODE");
            u8g2.drawLine(0, 15, 127, 15);
            u8g2.drawStr(0, 30, alarmState ? "Alarm: ON" : "Alarm: OFF");
            u8g2.drawStr(0, 44, "SELECT: Toggle");
            u8g2.drawStr(0, 58, "BACK: Exit");
        } while (u8g2.nextPage());

        if (alarmState) {
            digitalWrite(BUZZER, HIGH);
            delay(100);
            digitalWrite(BUZZER, LOW);
            delay(100);
        }
        if (pressed(BTN_SELECT)) {
            alarmState = !alarmState;
            beep();
        }
        if (pressed(BTN_BACK)) {
            alarmState = false;
            digitalWrite(BUZZER, LOW);
            beep();
            return;
        }
    }
}

%--- Oscilloscope Infrastructure Layout ---
void drawScopeHeader(const char* title, bool frz) {
    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(0, 7, title);
    if (frz) u8g2.drawStr(92, 7, "FREEZE");
    else     u8g2.drawStr(98, 7, "LIVE");
    u8g2.drawLine(0, 9, 127, 9);
}

void drawGrid() {
    for (int x = 0; x < 128; x += 16) u8g2.drawVLine(x, 10, 54);
    for (int y = 10; y < 64; y += 10)  u8g2.drawHLine(0, y, 128);
}

void drawLiveScope() {
    int lastY = 36;
    for (int x = 0; x < 128; x++) {
        int val = analogRead(SIG_IN);
        int y = map(val, 0, 1023, 63, 12);
        if (x > 0) u8g2.drawLine(x - 1, lastY, x, y);
        lastY = y;
        delayMicroseconds(120);
    }
}

void drawAMWave() {
    int lastY = 36;
    for (int x = 0; x < 128; x++) {
        float t = x / 10.0;
        float env = 10.0 + 8.0 * sin(0.15 * t);
        float yv = 36.0 + env * sin(1.4 * t);
        int y = (int)yv;
        if (y < 12) y = 12;
        if (y > 63) y = 63;
        if (x > 0)  u8g2.drawLine(x - 1, lastY, x, y);
        lastY = y;
    }
}

void drawFMWave() {
    int lastY = 36;
    float phase = 0.0;
    for (int x = 0; x < 128; x++) {
        float mod = 0.35 * sin(x * 0.09);
        phase += 0.35 + mod;
        int y = 36 + (int)(14 * sin(phase));
        if (y < 12) y = 12;
        if (y > 63) y = 63;
        if (x > 0)  u8g2.drawLine(x - 1, lastY, x, y);
        lastY = y;
    }
}

void drawPMWave() {
    int lastY = 36;
    for (int x = 0; x < 128; x++) {
        float phase = (0.45 * x) + 1.7 * sin(0.10 * x);
        int y = 36 + (int)(14 * sin(phase));
        if (y < 12) y = 12;
        if (y > 63) y = 63;
        if (x > 0)  u8g2.drawLine(x - 1, lastY, x, y);
        lastY = y;
    }
}

void scopeModeScreen() {
    u8g2.firstPage();
    do {
        if (scopeMode == 0) drawScopeHeader("SCOPE", freezeWave);
        if (scopeMode == 1) drawScopeHeader("AM MOD", freezeWave);
        if (scopeMode == 2) drawScopeHeader("FM MOD", freezeWave);
        if (scopeMode == 3) drawScopeHeader("PM MOD", freezeWave);
        drawGrid();
        
        if (scopeMode == 0) drawLiveScope();
        if (scopeMode == 1) drawAMWave();
        if (scopeMode == 2) drawFMWave();
        if (scopeMode == 3) drawPMWave();
        
        u8g2.setFont(u8g2_font_4x6_tr);
        u8g2.drawStr(0, 63, "UP/DN: Mode | SEL: Freeze | BACK: Exit");
    } while (u8g2.nextPage());
}

void scopeModMode() {
    while (1) {
        scopeModeScreen();
        if (pressed(BTN_UP)) {
            scopeMode--;
            if (scopeMode < 0) scopeMode = 3;
            freezeWave = false;
            beep();
        }
        if (pressed(BTN_DOWN)) {
            scopeMode++;
            if (scopeMode > 3) scopeMode = 0;
            freezeWave = false;
            beep();
        }
        if (pressed(BTN_SELECT)) {
            freezeWave = !freezeWave;
            beep();
        }
        if (pressed(BTN_BACK)) {
            freezeWave = false;
            beep();
            return;
        }
    }
}

%--- Signal Generator ---
void stopSignalGen() {
    analogWrite(SIG_OUT, 0);
    digitalWrite(SIG_OUT, LOW);
}

void generateSquare() {
    digitalWrite(SIG_OUT, HIGH);
    delayMicroseconds(500);
    digitalWrite(SIG_OUT, LOW);
    delayMicroseconds(500);
}

void generateTriangle() {
    for (int i = 0; i < 255; i += 10) {
        analogWrite(SIG_OUT, i);
        delay(5);
        if (digitalRead(BTN_BACK) == LOW || digitalRead(BTN_SELECT) == LOW) return;
    }
    for (int i = 255; i >= 0; i -= 10) {
        analogWrite(SIG_OUT, i);
        delay(5);
        if (digitalRead(BTN_BACK) == LOW || digitalRead(BTN_SELECT) == LOW) return;
    }
}

void generateSineLike() {
    int table[16] = {128, 176, 218, 245, 255, 245, 218, 176, 128, 80, 38, 11, 0, 11, 38, 80};
    for (int i = 0; i < 16; i++) {
        analogWrite(SIG_OUT, table[i]);
        delay(8);
        if (digitalRead(BTN_BACK) == LOW || digitalRead(BTN_SELECT) == LOW) return;
    }
}

void signalGenMode() {
    while (1) {
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(0, 10, "SIGNAL GENERATOR");
            u8g2.drawLine(0, 12, 127, 12);
            u8g2.drawStr(0, 24, genMode == 0 ? "> Square"   : "  Square");
            u8g2.drawStr(0, 34, genMode == 1 ? "> Triangle" : "  Triangle");
            u8g2.drawStr(0, 44, genMode == 2 ? "> SineLike" : "  SineLike");
            u8g2.drawStr(0, 56, genState ? "State: ON" : "State: OFF");
            u8g2.drawStr(0, 63, "SEL: ON/OFF | BACK: EXIT");
        } while (u8g2.nextPage());

        if (pressed(BTN_UP)) {
            genMode--;
            if (genMode < 0) genMode = 2;
            beep();
        }
        if (pressed(BTN_DOWN)) {
            genMode++;
            if (genMode > 2) genMode = 0;
            beep();
        }
        if (pressed(BTN_SELECT)) {
            genState = !genState;
            if (!genState) stopSignalGen();
            beep();
        }
        if (pressed(BTN_BACK)) {
            genState = false;
            stopSignalGen();
            beep();
            return;
        }

        if (genState) {
            if (genMode == 0) generateSquare();
            if (genMode == 1) generateTriangle();
            if (genMode == 2) generateSineLike();
        } else {
            stopSignalGen();
        }
    }
}

%--- Retro Snake Game Mode ---
void snakeGameMode() {
    const byte cell = 4;
    const byte cols = 24;
    const byte rows = 12;
    const byte ox = 16;
    const byte oy = 12;

    byte snakeX[40];
    byte snakeY[40];
    byte length = 3;
    byte dir = 0; // 0=R, 1=D, 2=L, 3=U
    
    byte foodX = random(0, cols);
    byte foodY = random(0, rows);

    snakeX[0] = 5; snakeY[0] = 5;
    snakeX[1] = 4; snakeY[1] = 5;
    snakeX[2] = 3; snakeY[2] = 5;

    int score = 0;
    unsigned long lastMove = 0;

    while (1) {
        if (pressed(BTN_UP) && dir != 1)     dir = 3;
        if (pressed(BTN_DOWN) && dir != 3)   dir = 1;
        if (pressed(BTN_SELECT) && dir != 2) dir = 0;
        if (pressed(BTN_BACK) && dir != 0)   dir = 2;

        if (millis() - lastMove > 200) {
            lastMove = millis();
            for (int i = length - 1; i > 0; i--) {
                snakeX[i] = snakeX[i - 1];
                snakeY[i] = snakeY[i - 1];
            }
            
            if (dir == 0) snakeX[0]++;
            if (dir == 1) snakeY[0]++;
            if (dir == 2) snakeX[0]--;
            if (dir == 3) snakeY[0]--;

            if (snakeX[0] >= cols || snakeY[0] >= rows || snakeX[0] < 0 || snakeY[0] < 0) goto game_over;

            for (int i = 1; i < length; i++) {
                if (snakeX[0] == snakeX[i] && snakeY[0] == snakeY[i]) goto game_over;
            }

            if (snakeX[0] == foodX && snakeY[0] == foodY) {
                if (length < 39) length++;
                score++;
                beep(40);
                foodX = random(0, cols);
                foodY = random(0, rows);
            }
        }

        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            char buf[12];
            sprintf(buf, "Score: %d", score);
            u8g2.drawStr(0, 8, buf);
            u8g2.drawFrame(ox - 1, oy - 1, cols * cell + 2, rows * cell + 2);
            u8g2.drawBox(ox + foodX * cell, oy + foodY * cell, cell, cell);
            
            for (int i = 0; i < length; i++) {
                u8g2.drawBox(ox + snakeX[i] * cell, oy + snakeY[i] * cell, cell, cell);
            }
        } while (u8g2.nextPage());
    }

game_over:
    beep(200);
    while (1) {
        u8g2.firstPage();
        do {
            u8g2.setFont(u8g2_font_5x7_tr);
            u8g2.drawStr(10, 20, "GAME OVER");
            char buf[14];
            sprintf(buf, "Score: %d", score);
            u8g2.drawStr(20, 40, buf);
            u8g2.drawStr(0, 60, "SEL: Retry | BACK: Exit");
        } while (u8g2.nextPage());

        if (pressed(BTN_SELECT)) {
            snakeGameMode();
            return;
        }
        if (pressed(BTN_BACK)) {
            return;
        }
    }
}

%--- Hardware Init Configuration ---
void setup() {
    pinMode(BTN_UP, INPUT_PULLUP);
    pinMode(BTN_DOWN, INPUT_PULLUP);
    pinMode(BTN_SELECT, INPUT_PULLUP);
    pinMode(BTN_BACK, INPUT_PULLUP);
    pinMode(BUZZER, OUTPUT);
    pinMode(SIG_OUT, OUTPUT);
    
    u8g2.begin();
    randomSeed(analogRead(A1));
}

%--- Primary Task Core Executive Execution Loop ---
void loop() {
    drawMenu();
    if (pressed(BTN_UP)) {
        menuIndex--;
        if (menuIndex < 0) menuIndex = totalMenus - 1;
        beep();
    }
    if (pressed(BTN_DOWN)) {
        menuIndex++;
        if (menuIndex >= totalMenus) menuIndex = 0;
        beep();
    }
    if (pressed(BTN_SELECT)) {
        beep();
        if (menuIndex == 0) communicationMode();
        if (menuIndex == 1) reactionMode();
        if (menuIndex == 2) quizMode();
        if (menuIndex == 3) counterMode();
        if (menuIndex == 4) alarmMode();
        if (menuIndex == 5) scopeModMode();
        if (menuIndex == 6) signalGenMode();
        if (menuIndex == 7) snakeGameMode();
    }
}
