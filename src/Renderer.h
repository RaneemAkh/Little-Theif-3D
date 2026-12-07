// Declares the interface for rendering the 3D scene and user interface.
#pragma once

#include <GL/glew.h>
#include <string>

class Renderer {
public:
    void initialize();
    void draw();
private:
    GLuint floorTexture_ = 0;
    GLuint wallTexture_ = 0;
    GLuint woodTexture_ = 0;
    GLuint bookTexture_ = 0;
    GLuint rugTexture_ = 0;
    GLuint paperTexture_ = 0;
    GLuint loadTexture(const char* path);

    void setupCamera();
    void setupLighting();
    void drawRoom();
    void drawDesk();
    void drawDecor();
    void drawPuzzleItems();
    void drawCharacter();
    void drawCoin();
    void drawHud();
    void drawText(float x, float y, const std::string& text, void* font, float r, float g, float b);
    void drawRect(float x, float y, float width, float height, float r, float g, float b, float a);
    void drawCube(const float* centre, const float* size, GLuint texture, float r = 1, float g = 1, float b = 1);
    void drawTexturedPlane(float x1, float z1, float x2, float z2, float y, GLuint texture, float tileX, float tileZ);
};

extern Renderer gRenderer;
