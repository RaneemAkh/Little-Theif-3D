// Starts the application, initializes OpenGL/GLUT, and connects window events to the game and renderer.
#include "Audio.h"
#include "Game.h"
#include "Renderer.h"

#include <chrono>
#include <cstdio>
#include <GL/glew.h>
#include <GL/freeglut.h>

Game gGame;
Renderer gRenderer;

namespace {
using Clock = std::chrono::steady_clock;
Clock::time_point previousFrame;

// Renders the current frame.
void displayCallback() { gRenderer.draw(); }

// Updates the game window dimensions and viewport when the window is resized.
void reshapeCallback(int w,int h) {
    gGame.reshape(w,h);
    glViewport(0,0,w,h);
    glutPostRedisplay();
}
// Forwards ordinary key presses to the game logic.
void keyboardCallback(unsigned char key,int,int) { gGame.keyDown(key); glutPostRedisplay(); }
// Notifies the game logic when a key is released, stopping continuous movement.
void keyboardUpCallback(unsigned char key,int,int) { gGame.keyUp(key); }
// Forwards arrow-key and other special-key presses.
void specialCallback(int key,int,int) { gGame.specialDown(key); }
// Forwards special-key releases to the game logic.
void specialUpCallback(int key,int,int) { gGame.specialUp(key); }
// Forwards mouse clicks to the game and requests a screen refresh.
void mouseCallback(int button,int state,int x,int y) { gGame.mouseButton(button,state,x,y); glutPostRedisplay(); }
// Forwards mouse movement while dragging an item or orbiting the camera.
void motionCallback(int x,int y) { gGame.mouseMove(x,y); glutPostRedisplay(); }
// Calculates frame time so movement and animation are independent of frame rate.
void idleCallback() {
    const auto now=Clock::now();
    const float dt=std::chrono::duration<float>(now-previousFrame).count();
    previousFrame=now;
    gGame.update(dt);
    glutPostRedisplay();
}
}

// Initializes the libraries and window, registers input and rendering callbacks, and starts the GLUT loop.
int main(int argc,char** argv) {
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_DEPTH|GLUT_MULTISAMPLE);
    glutInitWindowSize(1280,800);
    glutInitWindowPosition(80,45);
    glutCreateWindow("Little Thief 3D: The Desk Heist");

    glewExperimental=GL_TRUE;
    const GLenum glewResult=glewInit();
    if(glewResult!=GLEW_OK) {
        std::fprintf(stderr,"GLEW initialization failed: %s\n",glewGetErrorString(glewResult));
        return 1;
    }
    // GLEW may leave GL_INVALID_ENUM on legacy compatibility contexts; clear it once.
    while(glGetError()!=GL_NO_ERROR) {}
    std::printf("OpenGL renderer: %s\n",reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    std::printf("OpenGL version : %s\n",reinterpret_cast<const char*>(glGetString(GL_VERSION)));

    gGame.initialize();
    gRenderer.initialize();
    previousFrame=Clock::now();

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
    glutPassiveMotionFunc(motionCallback);
    glutIdleFunc(idleCallback);
    glutIgnoreKeyRepeat(1);
    glutSetCursor(GLUT_CURSOR_CROSSHAIR);

    glutMainLoop();
    Audio::stopMusic();
    return 0;
}
