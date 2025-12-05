#include <windows.h>
#include <GL/gl.h>
#include <GL/glut.h>
#include <cmath>

// Traffic light states
enum LightState { RED = 0, YELLOW = 1, GREEN = 2 };

static LightState currentState = RED;
static bool autoMode = true; // auto cycle by default
static int windowWidth = 600;
static int windowHeight = 600;

// Button bounds (in normalized device coords or screen?) We'll use screen pixel coords for simplicity
struct Rect { int x, y, w, h; };
static Rect button = { 220, 20, 160, 40 }; // bottom center "Next" button

void drawCircle(float cx, float cy, float r, int num_segments)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= num_segments; ++i)
    {
        float theta = 2.0f * 3.1415926f * (float)i / (float)num_segments;
        float x = r * cosf(theta);
        float y = r * sinf(theta);
        glVertex2f(cx + x, cy + y);
    }
    glEnd();
}

void setColorForState(LightState state, LightState self)
{
    if (state == self)
    {
        // active light: bright color
        switch (self)
        {
        case RED: glColor3f(1.0f, 0.0f, 0.0f); break;
        case YELLOW: glColor3f(1.0f, 1.0f, 0.0f); break;
        case GREEN: glColor3f(0.0f, 0.8f, 0.0f); break;
        }
    }
    else
    {
        // inactive light: dim gray
        glColor3f(0.2f, 0.2f, 0.2f);
    }
}

void drawButton()
{
    // Switch to orthographic pixel coordinates to draw UI button
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // Button background
    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    glVertex2i(button.x, button.y);
    glVertex2i(button.x + button.w, button.y);
    glVertex2i(button.x + button.w, button.y + button.h);
    glVertex2i(button.x, button.y + button.h);
    glEnd();

    // Button border
    glColor3f(0.8f, 0.8f, 0.8f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(button.x, button.y);
    glVertex2i(button.x + button.w, button.y);
    glVertex2i(button.x + button.w, button.y + button.h);
    glVertex2i(button.x, button.y + button.h);
    glEnd();

    // Button text
    const char* label = "Next";
    int textX = button.x + 20;
    int textY = button.y + button.h / 2 - 4;
    glColor3f(1.0f, 1.0f, 1.0f);
    glRasterPos2i(textX, textY);
    for (const char* c = label; *c; ++c)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);

    // Restore matrices
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    // Background
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    // Draw traffic light housing
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(-0.3f, -0.8f);
    glVertex2f(0.3f, -0.8f);
    glVertex2f(0.3f, 0.8f);
    glVertex2f(-0.3f, 0.8f);
    glEnd();

    // Positions for the three lights (in NDC)
    float r = 0.2f; // circle radius
    float cx = 0.0f;
    float redY = 0.5f;
    float yellowY = 0.0f;
    float greenY = -0.5f;

    // Red light
    setColorForState(currentState, RED);
    drawCircle(cx, redY, r, 64);
    // Yellow light
    setColorForState(currentState, YELLOW);
    drawCircle(cx, yellowY, r, 64);
    // Green light
    setColorForState(currentState, GREEN);
    drawCircle(cx, greenY, r, 64);

    // Draw info text in pixel coords
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor3f(1.0f, 1.0f, 1.0f);
    const char* modeText = autoMode ? "Mode: Auto (click Next to step manually)" : "Mode: Manual";
    glRasterPos2i(10, windowHeight - 24);
    for (const char* c = modeText; *c; ++c)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    // Draw manual button
    drawButton();

    glutSwapBuffers();
}

void advanceState()
{
    switch (currentState)
    {
    case RED: currentState = GREEN; break; // typical sequence can be RED -> GREEN
    case GREEN: currentState = YELLOW; break;
    case YELLOW: currentState = RED; break;
    }
}

void timerFunc(int value)
{
    if (autoMode)
    {
        advanceState();
        glutPostRedisplay();
    }
    // Reschedule timer every 2 seconds
    glutTimerFunc(2000, timerFunc, 0);
}

void mouseFunc(int buttonCode, int state, int x, int y)
{
    if (buttonCode == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        // GLUT y is from top? In freeglut, y=0 at top-left. Convert to bottom-origin pixel coords used in ortho.
        int yBottomOrigin = windowHeight - y;
        if (x >= button.x && x <= button.x + button.w && yBottomOrigin >= button.y && yBottomOrigin <= button.y + button.h)
        {
            // Clicking button: advance once and switch to manual mode
            autoMode = false;
            advanceState();
            glutPostRedisplay();
        }
    }
}

void keyboardFunc(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 'a': // toggle auto mode
    case 'A': autoMode = !autoMode; glutPostRedisplay(); break;
    case 'n': // next state manually
    case 'N': autoMode = false; advanceState(); glutPostRedisplay(); break;
    case 27: // ESC
        exit(0);
        break;
    }
}

void reshape(int w, int h)
{
    windowWidth = w;
    windowHeight = h;
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Keep default for NDC drawing; we'll set ortho when needed
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("OpenGL Traffic Light");

    // Set a dark background
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouseFunc);
    glutKeyboardFunc(keyboardFunc);

    // Start timer for auto mode
    glutTimerFunc(2000, timerFunc, 0);

    glutMainLoop();
    return 0;
}
