#include <windows.h>
#include <GL/gl.h>
#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>

// Window size
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

// ================= Game State =================
float ballX = 0.0f;
float ballY = 1.0f;
float ballRadius = 0.05f;
float ballSpeed = 0.010f;

float basketX = 0.0f;
float basketWidth = 0.25f;
float basketHeight = 0.05f;
float basketSpeed = 0.04f;

int score = 0;
int highScore = 0;
int lives = 3;
bool paused = false;

const char* HIGH_SCORE_FILE = "highscore.txt";

// ================= Utils =================
inline float clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

void drawText(float x, float y, const char* str) {
    glRasterPos2f(x, y);
    for (const char* p = str; *p; ++p)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
}

// ================= High Score =================
void loadHighScore() {
    FILE* file = nullptr;
    errno_t err = fopen_s(&file, HIGH_SCORE_FILE, "r");
    if (err == 0 && file) {
        fscanf_s(file, "%d", &highScore);
        fclose(file);
    }
}

void saveHighScore() {
    FILE* file = nullptr;
    errno_t err = fopen_s(&file, HIGH_SCORE_FILE, "w");
    if (err == 0 && file) {
        fprintf_s(file, "%d", highScore);
        fclose(file);
    }
}

// ================= Game Logic =================
void resetBall() {
    ballX = (float)((rand() % 200) - 100) / 100.0f;
    ballY = 1.0f + ballRadius;
}

void init() {
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    loadHighScore();
    resetBall();
}

void drawBall() {
    glColor3f(1.0f, 0.6f, 0.0f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(ballX, ballY);

    const int segments = 32;
    for (int i = 0; i <= segments; ++i) {
        float ang = 2.0f * 3.1415926f * i / segments;
        glVertex2f(
            ballX + cosf(ang) * ballRadius,
            ballY + sinf(ang) * ballRadius
        );
    }
    glEnd();
}

void drawBasket() {
    glColor3f(0.2f, 0.7f, 1.0f);

    float left = basketX - basketWidth * 0.5f;
    float right = basketX + basketWidth * 0.5f;
    float bottom = -1.0f + basketHeight;
    float top = bottom + basketHeight;

    glBegin(GL_QUADS);
    glVertex2f(left, bottom);
    glVertex2f(right, bottom);
    glVertex2f(right, top);
    glVertex2f(left, top);
    glEnd();
}

void update() {
    if (paused) return;

    ballY -= ballSpeed;

    basketX = clamp(
        basketX,
        -1.0f + basketWidth * 0.5f,
        1.0f - basketWidth * 0.5f
    );

    float basketBottom = -1.0f + basketHeight;
    float basketTop = basketBottom + basketHeight;

    // Catch ball
    if (ballY - ballRadius <= basketTop &&
        ballY + ballRadius >= basketBottom) {

        float left = basketX - basketWidth * 0.5f;
        float right = basketX + basketWidth * 0.5f;

        if (ballX >= left && ballX <= right) {
            score++;

            if (score > highScore) {
                highScore = score;
                saveHighScore();
            }

            ballSpeed *= 1.10f;
            resetBall();
        }
    }

    // Miss
    if (ballY < -1.2f) {
        lives--;
        score = 0;
        resetBall();

        if (lives <= 0) {
            saveHighScore();
            exit(0);
        }
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawBall();
    drawBasket();

    glColor3f(1, 1, 1);
    char buf[128];
    std::snprintf(
        buf,
        sizeof(buf),
        "Score: %d   High Score: %d   Speed: %.3f   Lives: %d",
        score, highScore, ballSpeed, lives
    );
    drawText(-0.95f, 0.9f, buf);

    if (paused)
        drawText(-0.1f, 0.0f, "PAUSED");

    glutSwapBuffers();
}

void timer(int) {
    update();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

// ================= Input =================
void specialKeys(int key, int, int) {
    if (key == GLUT_KEY_LEFT)  basketX -= basketSpeed;
    if (key == GLUT_KEY_RIGHT) basketX += basketSpeed;
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
    case 'a': case 'A': basketX -= basketSpeed; break;
    case 'd': case 'D': basketX += basketSpeed; break;
    case 'p': case 'P': paused = !paused; break;
    case 27: exit(0);
    }
}

// ================= Main =================
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("Catch The Ball - High Score");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(0, timer, 0);

    glutMainLoop();
    return 0;
}