// Implements texture loading and renders the room, items, character, and game interface.
#include "Renderer.h"
#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <GL/freeglut.h>
#include <GL/glu.h>
#include <IL/il.h>

namespace {
constexpr float PI = 3.1415926535f;

// Sets the material's reflection properties for the next object to be drawn.
void setMaterial(float r, float g, float b, float shine = 24.0f) {
    const GLfloat diffuse[] = {r,g,b,1.0f};
    const GLfloat ambient[] = {r*0.38f,g*0.38f,b*0.38f,1.0f};
    const GLfloat specular[] = {0.22f,0.22f,0.22f,1.0f};
    glMaterialfv(GL_FRONT_AND_BACK,GL_DIFFUSE,diffuse);
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT,ambient);
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,specular);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,shine);
}

// Draws a unit cube centered at the origin with normals and texture coordinates for each face.
void drawUnitCube() {
    glBegin(GL_QUADS);
    // Front (+Z)
    glNormal3f(0,0,1); glTexCoord2f(0,0); glVertex3f(-.5f,-.5f,.5f); glTexCoord2f(1,0); glVertex3f(.5f,-.5f,.5f); glTexCoord2f(1,1); glVertex3f(.5f,.5f,.5f); glTexCoord2f(0,1); glVertex3f(-.5f,.5f,.5f);
    // Back (-Z)
    glNormal3f(0,0,-1); glTexCoord2f(0,0); glVertex3f(.5f,-.5f,-.5f); glTexCoord2f(1,0); glVertex3f(-.5f,-.5f,-.5f); glTexCoord2f(1,1); glVertex3f(-.5f,.5f,-.5f); glTexCoord2f(0,1); glVertex3f(.5f,.5f,-.5f);
    // Right (+X)
    glNormal3f(1,0,0); glTexCoord2f(0,0); glVertex3f(.5f,-.5f,.5f); glTexCoord2f(1,0); glVertex3f(.5f,-.5f,-.5f); glTexCoord2f(1,1); glVertex3f(.5f,.5f,-.5f); glTexCoord2f(0,1); glVertex3f(.5f,.5f,.5f);
    // Left (-X)
    glNormal3f(-1,0,0); glTexCoord2f(0,0); glVertex3f(-.5f,-.5f,-.5f); glTexCoord2f(1,0); glVertex3f(-.5f,-.5f,.5f); glTexCoord2f(1,1); glVertex3f(-.5f,.5f,.5f); glTexCoord2f(0,1); glVertex3f(-.5f,.5f,-.5f);
    // Top (+Y)
    glNormal3f(0,1,0); glTexCoord2f(0,0); glVertex3f(-.5f,.5f,.5f); glTexCoord2f(1,0); glVertex3f(.5f,.5f,.5f); glTexCoord2f(1,1); glVertex3f(.5f,.5f,-.5f); glTexCoord2f(0,1); glVertex3f(-.5f,.5f,-.5f);
    // Bottom (-Y)
    glNormal3f(0,-1,0); glTexCoord2f(0,0); glVertex3f(-.5f,-.5f,-.5f); glTexCoord2f(1,0); glVertex3f(.5f,-.5f,-.5f); glTexCoord2f(1,1); glVertex3f(.5f,-.5f,.5f); glTexCoord2f(0,1); glVertex3f(-.5f,-.5f,.5f);
    glEnd();
}

// Applies the cube's transform and material, then draws it at the specified position and size.
void cubeAt(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b) {
    glPushMatrix();
    glTranslatef(x,y,z);
    glScalef(sx,sy,sz);
    setMaterial(r,g,b);
    glutSolidCube(1.0);
    glPopMatrix();
}

// Draws a scaled sphere for scene objects and character parts.
void sphereAt(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b) {
    glPushMatrix(); glTranslatef(x,y,z); glScalef(sx,sy,sz); setMaterial(r,g,b,38); glutSolidSphere(1.0,20,16); glPopMatrix();
}

// Creates a cylinder with capped ends, then frees the temporary GLU object.
void cylinderAt(float x,float y,float z,float radius,float height,float r,float g,float b) {
    GLUquadric* q = gluNewQuadric();
    glPushMatrix(); glTranslatef(x,y,z); glRotatef(-90,1,0,0); setMaterial(r,g,b,28);
    gluCylinder(q,radius,radius,height,18,2);
    gluDisk(q,0,radius,18,1);
    glTranslatef(0,0,height); gluDisk(q,0,radius,18,1);
    glPopMatrix();
    gluDeleteQuadric(q);
}

// Draws a 3D line with lighting temporarily disabled so its color remains unchanged.
void drawLine3D(float x1,float y1,float z1,float x2,float y2,float z2,float width,float r,float g,float b) {
    glDisable(GL_LIGHTING); glLineWidth(width); glColor3f(r,g,b);
    glBegin(GL_LINES); glVertex3f(x1,y1,z1); glVertex3f(x2,y2,z2); glEnd();
    glLineWidth(1.0f); glEnable(GL_LIGHTING);
}

// Draws a horizontal ring from line segments, for example to mark target positions.
void drawRing(float x,float y,float z,float radius,float r,float g,float b) {
    glDisable(GL_LIGHTING); glColor4f(r,g,b,.82f); glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<64;++i){ const float a=2*PI*i/64.0f; glVertex3f(x+std::cos(a)*radius,y,z+std::sin(a)*radius); }
    glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);
}

// Draws an oval plant leaf with the specified position, rotation, and scale.
void drawLeaf(float x,float y,float z,float angle,float scale) {
    glPushMatrix(); glTranslatef(x,y,z); glRotatef(angle,0,0,1); glScalef(scale,scale*1.8f,scale*.35f);
    setMaterial(.20f,.48f,.27f); glutSolidSphere(1,12,10); glPopMatrix();
}
}

// Loads an image from the textures directory and converts it to an OpenGL texture; returns zero on failure.
GLuint Renderer::loadTexture(const char* path) {
    ILuint image = 0;
    ilGenImages(1,&image);
    ilBindImage(image);
    std::string fullPath = std::string("assets/textures/") + path;
    // DevIL's ilLoadImage expects a narrow const char* path on Windows too.
    if (!ilLoadImage(fullPath.c_str())) {
        std::fprintf(stderr,"[DevIL] Could not load %s (using material colour instead).\n",fullPath.c_str());
        ilDeleteImages(1,&image);
        return 0;
    }
    ilConvertImage(IL_RGBA,IL_UNSIGNED_BYTE);
    const int width = static_cast<int>(ilGetInteger(IL_IMAGE_WIDTH));
    const int height = static_cast<int>(ilGetInteger(IL_IMAGE_HEIGHT));
    GLuint texture = 0;
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    // Builds mipmap levels to improve texture appearance at different display sizes.
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_RGBA,width,height,GL_RGBA,GL_UNSIGNED_BYTE,ilGetData());
    ilDeleteImages(1,&image);
    return texture;
}

// Initializes DevIL and OpenGL state, then loads the scene textures.
void Renderer::initialize() {
    ilInit();
    floorTexture_ = loadTexture("floor.bmp");
    wallTexture_ = loadTexture("wall.bmp");
    woodTexture_ = loadTexture("wood.bmp");
    bookTexture_ = loadTexture("book.bmp");
    rugTexture_ = loadTexture("rug.bmp");
    paperTexture_ = loadTexture("paper.bmp");
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glShadeModel(GL_SMOOTH);
    glClearColor(.12f,.16f,.22f,1.0f);
}

// Sets up the projection matrix and camera position using the game settings.
void Renderer::setupCamera() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48.0,static_cast<double>(gGame.windowWidth())/gGame.windowHeight(),.12,90.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const float yaw = gGame.cameraYaw()*PI/180.0f;
    const float pitch = gGame.cameraPitch()*PI/180.0f;
    const float distance = gGame.cameraDistance();
    const float tx = .1f, ty = 1.18f, tz = -.1f;
    const float ex = tx + distance*std::cos(pitch)*std::sin(yaw);
    const float ey = ty + distance*std::sin(pitch);
    const float ez = tz + distance*std::cos(pitch)*std::cos(yaw);
    gluLookAt(ex,ey,ez,tx,ty,tz,0,1,0);
}

// Configures ambient lighting and two light sources for the scene.
void Renderer::setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    const GLfloat ambient[] = {.48f,.45f,.40f,1.0f};
    const GLfloat diffuse[] = {.95f,.86f,.71f,1.0f};
    const GLfloat position[] = {-3.0f,7.0f,3.0f,1.0f};
    const GLfloat fill[] = {.25f,.36f,.52f,1.0f};
    const GLfloat fillPosition[] = {5.0f,5.0f,-3.0f,1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
    glLightfv(GL_LIGHT0,GL_POSITION,position);
    glLightfv(GL_LIGHT1,GL_DIFFUSE,fill);
    glLightfv(GL_LIGHT1,GL_POSITION,fillPosition);
    glLightf(GL_LIGHT0,GL_CONSTANT_ATTENUATION,1.0f);
    glLightf(GL_LIGHT0,GL_LINEAR_ATTENUATION,.015f);
}

// Applies a position, size, and texture to a unit cube and draws it.
void Renderer::drawCube(const float* centre,const float* size,GLuint texture,float r,float g,float b) {
    glPushMatrix();
    glTranslatef(centre[0],centre[1],centre[2]);
    glScalef(size[0],size[1],size[2]);
    setMaterial(r,g,b,26);
    if (texture) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,texture); }
    else glDisable(GL_TEXTURE_2D);
    drawUnitCube();
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

// Draws a horizontal textured quad with the specified texture tiling.
void Renderer::drawTexturedPlane(float x1,float z1,float x2,float z2,float y,GLuint texture,float tileX,float tileZ) {
    setMaterial(1,1,1,10);
    if(texture){ glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,texture); }
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glTexCoord2f(0,0); glVertex3f(x1,y,z1);
    glTexCoord2f(0,tileZ); glVertex3f(x1,y,z2);
    glTexCoord2f(tileX,tileZ); glVertex3f(x2,y,z2);
    glTexCoord2f(tileX,0); glVertex3f(x2,y,z1);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

// Draws the room floor, walls, window, and curtains.
void Renderer::drawRoom() {
    // Warm oak floor and soft patterned rug.
    drawTexturedPlane(-8.0f,-6.5f,8.0f,6.5f,0.0f,floorTexture_,8,7);
    drawTexturedPlane(-2.5f,-2.35f,2.2f,2.25f,.012f,rugTexture_,2.5f,2.5f);

    // Back and left walls; the front remains open for a clear view of the puzzle.
    const float wallCol[] = {.83f,.75f,.63f,1};
    setMaterial(.82f,.75f,.64f,8);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,wallTexture_);
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);
    glTexCoord2f(0,0); glVertex3f(-8,0,-6.5f); glTexCoord2f(8,0); glVertex3f(8,0,-6.5f);
    glTexCoord2f(8,4); glVertex3f(8,8,-6.5f); glTexCoord2f(0,4); glVertex3f(-8,8,-6.5f);
    glEnd();
    glBegin(GL_QUADS);
    glNormal3f(1,0,0);
    glTexCoord2f(0,0); glVertex3f(-8,0,6.5f); glTexCoord2f(7,0); glVertex3f(-8,0,-6.5f);
    glTexCoord2f(7,4); glVertex3f(-8,8,-6.5f); glTexCoord2f(0,4); glVertex3f(-8,8,6.5f);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    // Baseboards.
    cubeAt(0,.13f,-6.35f,16,.26f,.18f,.48f,.29f,.18f);
    cubeAt(-7.88f,.13f,0,.18f,.26f,13,.48f,.29f,.18f);

    // Window with a bright warm sky tint.
    cubeAt(-4.55f,4.45f,-6.34f,3.15f,2.55f,.12f,.24f,.39f,.46f);
    cubeAt(-4.55f,4.45f,-6.23f,2.82f,2.22f,.05f,.70f,.83f,.86f);
    cubeAt(-4.55f,4.45f,-6.15f,.10f,2.25f,.08f,.91f,.85f,.68f);
    cubeAt(-4.55f,4.45f,-6.14f,2.88f,.10f,.08f,.91f,.85f,.68f);
    cubeAt(-4.55f,4.45f,-6.14f,.08f,2.25f,.08f,.91f,.85f,.68f);
    cubeAt(-3.12f,4.45f,-6.14f,.08f,2.25f,.08f,.91f,.85f,.68f);
    cubeAt(-4.55f,5.57f,-6.14f,2.95f,.09f,.08f,.91f,.85f,.68f);
    cubeAt(-4.55f,3.33f,-6.14f,2.95f,.09f,.08f,.91f,.85f,.68f);
    // Curtain panels.
    cubeAt(-6.38f,4.45f,-6.02f,.52f,2.95f,.22f,.65f,.39f,.34f);
    cubeAt(-2.72f,4.45f,-6.02f,.52f,2.95f,.22f,.65f,.39f,.34f);
    (void)wallCol;
}

// Draws the desktop, legs, drawers, and handles.
void Renderer::drawDesk() {
    // Tabletop.
    const float topC[] = {4.0f,2.63f,0.0f};
    const float topS[] = {5.10f,.24f,3.65f};
    drawCube(topC,topS,woodTexture_,.76f,.48f,.28f);
    // Four chunky legs.
    for (float x : {2.02f,5.98f}) for (float z : {-1.28f,1.28f}) {
        const float c[] = {x,1.30f,z}; const float s[] = {.30f,2.60f,.30f};
        drawCube(c,s,woodTexture_,.47f,.28f,.16f);
        cubeAt(x,.11f,z,.42f,.20f,.42f,.36f,.21f,.12f);
    }
    // Drawer fronts and brass handles on the near side.
    for (float x : {3.05f,4.30f}) {
        cubeAt(x,2.28f,1.58f,1.05f,.48f,.18f,.57f,.34f,.19f);
        cubeAt(x,2.31f,1.70f,.24f,.055f,.06f,.88f,.66f,.30f);
    }
    cubeAt(4.0f,2.50f,-1.72f,4.85f,.10f,.12f,.38f,.22f,.13f);
}

// Draws the lamp, pencils, papers, clock, picture, plant, and shelf.
void Renderer::drawDecor() {
    // Desk lamp: broad base, stem, angled arm and shade.
    cylinderAt(2.35f,2.78f,-1.05f,.34f,.09f,.22f,.24f,.27f);
    cylinderAt(2.35f,2.86f,-1.05f,.075f,.80f,.25f,.27f,.29f);
    glPushMatrix(); glTranslatef(2.35f,3.64f,-1.05f); glRotatef(-26,0,0,1);
    cylinderAt(.0f,.0f,.0f,.06f,.70f,.25f,.27f,.29f);
    glTranslatef(0,.63f,0); glRotatef(180,1,0,0); setMaterial(.91f,.67f,.35f,35); glutSolidCone(.44,.48,24,3);
    glPopMatrix();

    // Pencil cup and colourful pencils.
    cylinderAt(5.62f,2.78f,-.90f,.30f,.60f,.27f,.42f,.48f);
    for (int i=0;i<5;++i) {
        glPushMatrix(); glTranslatef(5.42f+i*.095f,3.40f,-.90f+(i%2)*.07f); glRotatef((i-2)*5,0,0,1);
        cylinderAt(0,0,0,.035f,.76f,(i%2)?.88f:.92f,(i%2)?.39f:.67f,.22f);
        glPopMatrix();
    }
    // Paper stack with a folded corner and a tiny paperclip.
    const float paper1[] = {4.18f,2.79f,1.04f}; const float paperS[] = {1.18f,.055f,.82f};
    drawCube(paper1,paperS,paperTexture_,.92f,.89f,.78f);
    cubeAt(4.22f,2.825f,1.04f,.95f,.012f,.012f,.72f,.72f,.68f);
    glDisable(GL_LIGHTING); glColor3f(.52f,.58f,.61f); glLineWidth(2);
    glBegin(GL_LINE_STRIP); glVertex3f(3.88f,2.86f,.88f); glVertex3f(3.82f,2.88f,.93f); glVertex3f(3.84f,2.88f,1.12f); glVertex3f(3.94f,2.88f,1.12f); glEnd();
    glLineWidth(1); glEnable(GL_LIGHTING);

    // A small alarm clock on the rear wall.
    glPushMatrix(); glTranslatef(1.18f,5.35f,-6.18f); setMaterial(.38f,.28f,.22f); glutSolidTorus(.08,.48,12,28);
    glDisable(GL_LIGHTING); glColor3f(.94f,.87f,.72f); { GLUquadric* disk=gluNewQuadric(); gluDisk(disk,0,.41,32,1); gluDeleteQuadric(disk); }
    glColor3f(.28f,.25f,.20f); glLineWidth(2.0f);
    glBegin(GL_LINES); glVertex3f(0,0,.08f); glVertex3f(0,.27f,.08f); glVertex3f(0,0,.085f); glVertex3f(-.25f,0,.085f); glEnd();
    glLineWidth(1.0f); glEnable(GL_LIGHTING);
    glPopMatrix();

    // Framed art: a tiny mountain landscape.
    cubeAt(-.35f,4.50f,-6.23f,2.12f,1.42f,.14f,.36f,.22f,.13f);
    cubeAt(-.35f,4.50f,-6.13f,1.90f,1.20f,.05f,.78f,.83f,.73f);
    glDisable(GL_LIGHTING); glColor3f(.42f,.64f,.57f);
    glBegin(GL_TRIANGLES); glVertex3f(-1.18f,4.12f,-6.09f); glVertex3f(-.55f,4.93f,-6.09f); glVertex3f(.08f,4.12f,-6.09f); glEnd();
    glColor3f(.31f,.49f,.40f); glBegin(GL_TRIANGLES); glVertex3f(-.55f,4.12f,-6.08f); glVertex3f(.08f,4.78f,-6.08f); glVertex3f(.48f,4.12f,-6.08f); glEnd();
    glEnable(GL_LIGHTING);

    // Potted plant by the left wall.
    cylinderAt(-6.65f,.08f,-3.9f,.48f,.76f,.70f,.34f,.22f);
    cylinderAt(-6.65f,.82f,-3.9f,.51f,.12f,.34f,.22f,.15f);
    for(int i=0;i<7;++i) drawLeaf(-6.65f+std::sin(i*.9f)*.48f,1.45f+std::cos(i*1.3f)*.20f,-3.9f+std::cos(i*.9f)*.42f,(i-3)*24,.22f);
    // Wall shelf with a few small books.
    cubeAt(-6.75f,3.35f,-5.92f,1.85f,.16f,1.15f,.47f,.29f,.17f);
    cubeAt(-7.30f,3.68f,-5.90f,.30f,.53f,.72f,.61f,.28f,.24f);
    cubeAt(-6.92f,3.68f,-5.90f,.30f,.53f,.72f,.27f,.42f,.48f);
    cubeAt(-6.54f,3.68f,-5.90f,.30f,.53f,.72f,.77f,.57f,.28f);
}

// Draws the puzzle items, selection states, and placement markers.
void Renderer::drawPuzzleItems() {
    const auto& box = gGame.box();
    const auto& book = gGame.book();
    const auto& ruler = gGame.ruler();
    const bool stacked = gGame.isBookStacked();
    const float bookCentreY = stacked ? 1.0f + .14f : .14f;

    // Box with reinforced corners and a simple front label.
    glPushMatrix(); glTranslatef(box.position.x,.50f,box.position.z); glRotatef(box.yaw*180/PI,0,1,0);
    const float bc[] = {0,0,0}; const float bs[] = {1.35f,1.0f,1.35f};
    drawCube(bc,bs,woodTexture_,.67f,.43f,.25f);
    cubeAt(0,-.05f,.681f,.88f,.24f,.018f,.82f,.66f,.45f);
    cubeAt(0,-.05f,.697f,.68f,.035f,.02f,.41f,.27f,.16f);
    glPopMatrix();

    // Book has a visible spine, page block and a contrasting cover.
    glPushMatrix(); glTranslatef(book.position.x,bookCentreY,book.position.z); glRotatef(book.yaw*180/PI,0,1,0);
    const float coverC[] = {0,0,0}; const float coverS[] = {1.72f,.28f,1.18f};
    drawCube(coverC,coverS,bookTexture_,.49f,.22f,.28f);
    cubeAt(0,.018f,0,1.59f,.215f,1.08f,.88f,.82f,.66f);
    cubeAt(0,.13f,0,1.70f,.035f,1.16f,.38f,.13f,.18f);
    cubeAt(0,-.13f,0,1.70f,.035f,1.16f,.38f,.13f,.18f);
    glPopMatrix();

    // The ruler is a long, bevelled wooden beam. Pitch raises its far end.
    glPushMatrix();
    glTranslatef(ruler.position.x,ruler.position.y,ruler.position.z);
    glRotatef(ruler.yaw*180/PI,0,1,0);
    glRotatef(ruler.pitch*180/PI,0,0,1);
    const float rc[] = {0,0,0}; const float rs[] = {4.30f,.13f,.40f};
    drawCube(rc,rs,woodTexture_,.84f,.64f,.35f);
    cubeAt(0,.071f,0,4.12f,.012f,.035f,.28f,.22f,.16f);
    glDisable(GL_LIGHTING); glColor3f(.28f,.21f,.13f); glLineWidth(1.4f);
    glBegin(GL_LINES);
    for(int i=-18;i<=18;++i){ const float x=i*.105f; glVertex3f(x,.083f,-.14f); glVertex3f(x,.083f,(i%5==0)?.14f:-.04f); }
    glEnd(); glEnable(GL_LIGHTING);
    glPopMatrix();

    // Selected-item glow/outline.
    if (gGame.selectedItem()!=ItemType::None) {
        glDisable(GL_LIGHTING); glColor3f(1.0f,.82f,.28f); glLineWidth(2.5f);
        glPushMatrix();
        if(gGame.selectedItem()==ItemType::Box) { glTranslatef(box.position.x,.52f,box.position.z); glScalef(1.43f,1.08f,1.43f); }
        if(gGame.selectedItem()==ItemType::Book) { glTranslatef(book.position.x,bookCentreY,book.position.z); glScalef(1.80f,.34f,1.25f); }
        if(gGame.selectedItem()==ItemType::Ruler) { glTranslatef(ruler.position.x,ruler.position.y,ruler.position.z); glRotatef(ruler.yaw*180/PI,0,1,0); glRotatef(ruler.pitch*180/PI,0,0,1); glScalef(4.38f,.18f,.45f); }
        glutWireCube(1.0f); glPopMatrix(); glLineWidth(1); glEnable(GL_LIGHTING);
    }

    // Placement marker and bridge endpoints.
    drawRing(-4.0f,.025f,0.0f,.92f,.26f,.82f,.46f);
    if (stacked) {
        drawRing(-2.45f,1.30f,0.0f,.28f,.96f,.76f,.25f);
        drawRing(1.53f,2.77f,0.0f,.28f,.96f,.76f,.25f);
        drawLine3D(-2.45f,1.30f,0,1.53f,2.77f,0,2,.91f,.73f,.34f);
    }
    if (gGame.isBridgeReady()) {
        drawRing(-.45f,2.05f,0,.34f,.25f,.95f,.55f);
    }
}

// Draws the thief and contact shadow, and animates the limbs while walking.
void Renderer::drawCharacter() {
    const Vec3 p = gGame.playerPosition();
    const float swing = gGame.isMoving()
        ? std::sin(gGame.walkPhase()) * .48f
        : std::sin(gGame.animationTime() * 2.0f) * .035f;

    // Keep the character's OpenGL state isolated from the rest of the scene.
    // The shadow is translucent; every part of the thief is fully opaque.
    glPushAttrib(GL_ALL_ATTRIB_BITS);

    // Soft contact shadow.
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(.10f, .10f, .12f, .25f);

    glPushMatrix();
    glTranslatef(p.x, .025f, p.z);
    glScalef(.42f, .015f, .28f);
    glutSolidSphere(1.0, 20, 14);
    glPopMatrix();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    // Important: colour-material was enabled globally in initialize().
    // Disable it while drawing the thief so setMaterial() controls each
    // body part's actual diffuse/ambient colour instead of forcing white.
    glDisable(GL_COLOR_MATERIAL);
    glColor4f(1, 1, 1, 1);

    glPushMatrix();
    glTranslatef(p.x, p.y, p.z);

    // Shoes: black.
    sphereAt(-.14f, .10f, .015f, .18f, .11f, .15f, .025f, .025f, .03f);
    sphereAt( .14f, .10f, .015f, .18f, .11f, .15f, .025f, .025f, .03f);

    // Trousers: black, with a small walking animation.
    glPushMatrix();
    glTranslatef(-.13f, .22f, 0);
    glRotatef(swing * 48.0f, 0, 0, 1);
    sphereAt(0, .13f, 0, .105f, .25f, .105f, .025f, .025f, .03f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(.13f, .22f, 0);
    glRotatef(-swing * 48.0f, 0, 0, 1);
    sphereAt(0, .13f, 0, .105f, .25f, .105f, .025f, .025f, .03f);
    glPopMatrix();

    // Shirt: black base.
    sphereAt(0, .61f, 0, .30f, .42f, .23f, .025f, .025f, .03f);

    // Three white horizontal stripes wrapped around the shirt.
    glPushMatrix();
    glTranslatef(0, .61f, 0);
    glRotatef(90, 1, 0, 0);
    setMaterial(.95f, .94f, .90f, 20);
    const float stripePositions[] = {-.12f, 0.0f, .12f};
    for (float stripeZ : stripePositions) {
        glPushMatrix();
        glTranslatef(0, 0, stripeZ);
        glutSolidTorus(.025, .205, 12, 32);
        glPopMatrix();
    }
    glPopMatrix();

    // Backpack: black.
    sphereAt(-.24f, .62f, -.06f, .13f, .27f, .19f,
             .035f, .035f, .045f);

    // Sleeves: black; hands: natural skin tone.
    glPushMatrix();
    glTranslatef(-.27f, .78f, 0);
    glRotatef(-24.0f + swing * 35.0f, 0, 0, 1);
    sphereAt(0, -.20f, 0, .095f, .27f, .10f,
             .025f, .025f, .03f);
    sphereAt(0, -.40f, .03f, .09f, .10f, .09f,
             .84f, .64f, .48f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(.27f, .78f, 0);
    glRotatef(24.0f - swing * 35.0f, 0, 0, 1);
    sphereAt(0, -.20f, 0, .095f, .27f, .10f,
             .025f, .025f, .03f);
    sphereAt(0, -.40f, .03f, .09f, .10f, .09f,
             .84f, .64f, .48f);
    glPopMatrix();

    // Head and ears: natural skin tone.
    sphereAt(0, 1.12f, .015f, .255f, .27f, .235f,
             .88f, .68f, .52f);
    sphereAt(-.22f, 1.10f, 0, .065f, .10f, .07f,
             .82f, .59f, .45f);
    sphereAt(.22f, 1.10f, 0, .065f, .10f, .07f,
             .82f, .59f, .45f);

    // Black burglar glasses: dark lenses and a connecting bridge.
    cubeAt(0, 1.16f, .215f, .40f, .105f, .045f,
           .012f, .012f, .015f);
    sphereAt(-.09f, 1.16f, .245f, .075f, .060f, .025f,
             .012f, .012f, .015f);
    sphereAt(.09f, 1.16f, .245f, .075f, .060f, .025f,
             .012f, .012f, .015f);

    // Black burglar cap, without the previous red band.
    sphereAt(0, 1.34f, -.005f, .28f, .12f, .26f,
             .018f, .018f, .022f);
    sphereAt(0, 1.29f, .10f, .30f, .035f, .20f,
             .025f, .025f, .03f);

    glPopMatrix();

    // Restore blending, lighting, depth and material settings for later draws.
    glPopAttrib();
}

// Draws the animated coin and the sparkles around it.
void Renderer::drawCoin() {
    glPushMatrix();
    const float bob = std::sin(gGame.animationTime()*2.8f)*.055f;
    glTranslatef(5.25f,2.91f+bob,-.28f);
    glRotatef(gGame.coinSpin(),0,1,0);
    const GLfloat emission[] = {.24f,.15f,.025f,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,emission);
    setMaterial(1.0f,.72f,.16f,90);
    GLUquadric* q=gluNewQuadric();
    glRotatef(90,1,0,0);
    gluCylinder(q,.22,.22,.055,32,2);
    gluDisk(q,0,.22,32,1);
    glTranslatef(0,0,.055); gluDisk(q,0,.22,32,1);
    gluDeleteQuadric(q);
    const GLfloat noEmission[] = {0,0,0,1}; glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,noEmission);
    glPopMatrix();
    // Small star glints around the prize.
    glDisable(GL_LIGHTING); glColor3f(1.0f,.84f,.34f);
    const float pulse=.16f+std::sin(gGame.animationTime()*4)*.035f;
    glBegin(GL_LINES);
    glVertex3f(5.25f+pulse,3.15f,-.28f); glVertex3f(5.25f+pulse+.10f,3.15f,-.28f);
    glVertex3f(5.25f-pulse,3.15f,-.28f); glVertex3f(5.25f-pulse-.10f,3.15f,-.28f);
    glVertex3f(5.25f,3.15f,-.28f+pulse); glVertex3f(5.25f,3.15f,-.28f+pulse+.10f);
    glEnd(); glEnable(GL_LIGHTING);
}

// Draws bitmap text at a 2D position using the specified color and font.
void Renderer::drawText(float x,float y,const std::string& text,void* font,float r,float g,float b) {
    glColor3f(r,g,b); glRasterPos2f(x,y);
    for(unsigned char c : text) glutBitmapCharacter(font,c);
}

// Draws a colored, translucent rectangle for user-interface panels.
void Renderer::drawRect(float x,float y,float width,float height,float r,float g,float b,float a) {
    glColor4f(r,g,b,a); glBegin(GL_QUADS);
    glVertex2f(x,y); glVertex2f(x+width,y); glVertex2f(x+width,y+height); glVertex2f(x,y+height);
    glEnd();
}

// Draws the title, gameplay, pause, and victory interfaces over the 3D scene.
void Renderer::drawHud() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0,gGame.windowWidth(),0,gGame.windowHeight());
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);

    const int w=gGame.windowWidth(), h=gGame.windowHeight();
    if(gGame.state()==GameState::Playing) {
        drawRect(20,h-93,510,70,.055f,.075f,.10f,.78f);
        drawText(38,h-52,"THE DESK HEIST",GLUT_BITMAP_HELVETICA_18,.98f,.82f,.46f);
        drawText(38,h-76,gGame.objectiveText(),GLUT_BITMAP_HELVETICA_12,.91f,.92f,.88f);
        drawRect(20,18,w-40,48,.055f,.075f,.10f,.74f);
        drawText(36,46,"WASD / ARROWS  Move     SPACE  Jump     RIGHT MOUSE  Orbit     SCROLL  Zoom",GLUT_BITMAP_HELVETICA_12,.93f,.93f,.91f);
        drawText(36,29,"LEFT-DRAG  Move item     R  Rotate     T / G  Tilt ruler     Q / E  Raise / lower ruler     ESC  Pause",GLUT_BITMAP_HELVETICA_12,.79f,.84f,.84f);
        if(gGame.selectedItem()!=ItemType::None) {
            drawRect(w-265,h-90,245,62,.18f,.13f,.06f,.82f);
            drawText(w-248,h-53,"ITEM SELECTED",GLUT_BITMAP_HELVETICA_12,1,.82f,.38f);
            const char* label=gGame.selectedItem()==ItemType::Box?"WOODEN BOX":(gGame.selectedItem()==ItemType::Book?"THICK BOOK":"LONG RULER");
            drawText(w-248,h-75,label,GLUT_BITMAP_HELVETICA_18,1,1,.92f);
            if(gGame.selectedItem()==ItemType::Ruler) {
                const auto& ruler=gGame.ruler();
                char detail[100];
                std::snprintf(detail,sizeof(detail),"HEIGHT %.2f   TILT %.0f deg",ruler.position.y,ruler.pitch*180.0f/PI);
                drawText(w-248,h-105,detail,GLUT_BITMAP_HELVETICA_12,.90f,.91f,.88f);
            }
        }
        drawRect(w/2-245,75,490,34,.08f,.10f,.13f,.70f);
        drawText(w/2-230,96,gGame.hintText(),GLUT_BITMAP_HELVETICA_12,.97f,.89f,.64f);
    }

    if(gGame.state()==GameState::Title) {
        drawRect(0,0,w,h,.025f,.045f,.075f,.58f);
        drawRect(w/2-310,h/2-170,620,370,.055f,.075f,.10f,.88f);
        drawText(w/2-246,h/2+125,"LITTLE THIEF 3D",GLUT_BITMAP_TIMES_ROMAN_24,1.0f,.80f,.40f);
        drawText(w/2-224,h/2+85,"THE DESK HEIST",GLUT_BITMAP_HELVETICA_18,.93f,.94f,.89f);
        drawText(w/2-255,h/2+25,"A tiny thief. A giant desk. One clever way up.",GLUT_BITMAP_HELVETICA_18,.84f,.88f,.88f);
        drawText(w/2-230,h/2-12,"Arrange the box, stack the book, then build a ruler ramp.",GLUT_BITMAP_HELVETICA_12,.77f,.83f,.84f);
        drawRect(w/2-118,h/2-105,236,56,.76f,.43f,.17f,1);
        drawText(w/2-34,h/2-70,"START",GLUT_BITMAP_HELVETICA_18,.12f,.10f,.08f);
        drawText(w/2-130,h/2-137,"Click START or press ENTER",GLUT_BITMAP_HELVETICA_12,.77f,.82f,.84f);
    }

    if(gGame.state()==GameState::Paused) {
        drawRect(0,0,w,h,.015f,.025f,.045f,.65f);
        drawRect(w/2-205,h/2-135,410,270,.06f,.085f,.12f,.94f);
        drawText(w/2-60,h/2+74,"PAUSED",GLUT_BITMAP_TIMES_ROMAN_24,1,.81f,.43f);
        drawText(w/2-112,h/2+30,"Take a breath, little thief.",GLUT_BITMAP_HELVETICA_18,.90f,.92f,.88f);
        drawRect(w/2-110,h/2-30,220,48,.76f,.43f,.17f,1);
        drawText(w/2-43,h/2-1,"RESUME",GLUT_BITMAP_HELVETICA_18,.12f,.10f,.08f);
        drawText(w/2-95,h/2-75,"Press R to restart the puzzle",GLUT_BITMAP_HELVETICA_12,.78f,.84f,.86f);
    }

    if(gGame.state()==GameState::Won) {
        drawRect(0,0,w,h,.025f,.045f,.075f,.57f);
        drawRect(w/2-265,h/2-145,530,290,.055f,.075f,.10f,.92f);
        drawText(w/2-117,h/2+75,"YOU GOT IT!",GLUT_BITMAP_TIMES_ROMAN_24,1,.82f,.39f);
        drawText(w/2-184,h/2+34,"The tiniest heist. The biggest treasure.",GLUT_BITMAP_HELVETICA_18,.92f,.94f,.89f);
        drawText(w/2-145,h/2+2,"You built your own way to the top.",GLUT_BITMAP_HELVETICA_12,.80f,.86f,.86f);
        drawRect(w/2-118,h/2-83,236,52,.76f,.43f,.17f,1);
        drawText(w/2-53,h/2-51,"PLAY AGAIN",GLUT_BITMAP_HELVETICA_18,.12f,.10f,.08f);
        drawText(w/2-116,h/2-113,"Press R or click to try again",GLUT_BITMAP_HELVETICA_12,.78f,.84f,.86f);
    }

    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    // Restores the projection and model-view matrices after 2D rendering.
    glMatrixMode(GL_MODELVIEW); glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
}

// Renders a complete frame in order: room, furniture, items, character, then interface.
void Renderer::draw() {
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    setupCamera();
    setupLighting();
    drawRoom();
    drawDesk();
    drawDecor();
    drawPuzzleItems();
    drawCoin();
    drawCharacter();
    drawHud();
    glutSwapBuffers();
}
