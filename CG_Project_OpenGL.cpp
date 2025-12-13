#include <windows.h>
#include <GL/gl.h>
#include <GL/glut.h>
#include <cmath>
#include <cstdio>

// Window size
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

// Game state
float ballX = 0.0f;         // Ball horizontal position (in world coords)
float ballY = 1.0f;         // Ball vertical position (top -> bottom)
float ballRadius = 0.05f;   // Ball radius
float ballSpeed = 0.010f;   // Ball speed per frame 

float basketX = 0.0f;       // Basket horizontal position (center)
float basketWidth = 0.25f;  // Basket width
float basketHeight = 0.05f; // Basket height
float basketSpeed = 0.04f;  // Basket speed per key press

int score = 0;
bool paused = false;
int lives = 3;              // number of tries

// Convert screen coordinates to world coordinates in range [-1,1]
inline float clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void drawText(float x, float y, const char* str) {
    glRasterPos2f(x, y);
    for (const char* p = str; *p; ++p) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
    }
}

void resetBall() {
    ballX = (float)((rand() % 200) - 100) / 100.0f; // random between [-1,1]
    ballY = 1.0f + ballRadius; // start slightly above top
}

void init() {
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    resetBall();
}

void drawBall() {
    glColor3f(1.0f, 0.6f, 0.0f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(ballX, ballY);
    const int segments = 32;
    for (int i = 0; i <= segments; ++i) {
        float ang = (2.0f * 3.1415926f * i) / segments;
        float cx = ballX + cosf(ang) * ballRadius;
        float cy = ballY + sinf(ang) * ballRadius;
        glVertex2f(cx, cy);
    }
    glEnd();
}

void drawBasket() {
    glColor3f(0.2f, 0.7f, 1.0f);
    float left = basketX - basketWidth * 0.5f;
    float right = basketX + basketWidth * 0.5f;
    float bottom = -1.0f + basketHeight; // slightly above bottom edge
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

    ballY -= ballSpeed; // move ball down

    // Basket boundaries
    basketX = clamp(basketX, -1.0f + basketWidth * 0.5f, 1.0f - basketWidth * 0.5f);

    // Collision: when ball reaches basket Y range and X within basket width
    float basketTop = (-1.0f + basketHeight) + basketHeight;
    float basketBottom = (-1.0f + basketHeight);

    // If ball reaches basket area
    if (ballY - ballRadius <= basketTop && ballY + ballRadius >= basketBottom) {
        float left = basketX - basketWidth * 0.5f;
        float right = basketX + basketWidth * 0.5f;
        if (ballX >= left && ballX <= right) {
            // Caught
            score++;
            ballSpeed *= 1.10f; // increase speed by 10% each catch
            resetBall();
        }
    }

    // If ball goes below screen -> miss
    if (ballY < -1.2f) {
        resetBall();
        score = 0; // reset score on miss
        lives--;   // lose a life
        if (lives <= 0) {
            // Game over: exit or could display a message
            exit(0);
        }
        // Optionally slow down after miss (commented out)
        // ballSpeed = fmaxf(ballSpeed * 0.95f, 0.003f);
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawBall();
    drawBasket();

    // HUD
    glColor3f(1,1,1);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Score: %d  Speed: %.3f  Lives: %d", score, ballSpeed, lives);
    drawText(-0.95f, 0.9f, buf);
    if (paused) drawText(-0.1f, 0.0f, "Paused");

    glutSwapBuffers();
}

void timer(int value) {
    update();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0); // ~60 FPS
}

void specialKeys(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_LEFT:
            basketX -= basketSpeed;
            break;
        case GLUT_KEY_RIGHT:
            basketX += basketSpeed;
            break;
        default:
            break;
    }
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'a': case 'A':
            basketX -= basketSpeed;
            break;
        case 'd': case 'D':
            basketX += basketSpeed;
            break;
        case 'p': case 'P':
            paused = !paused;
            break;
        case 27: // ESC
            exit(0);
            break;
        default:
            break;
    }
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("Catch the Ball");

    init();

    glutDisplayFunc(display);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, timer, 0);

    glutMainLoop();
    return 0;
}
