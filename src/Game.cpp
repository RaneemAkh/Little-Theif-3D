// Implements the game rules, player movement, item interactions, and win checks.
#include "Game.h"
#include "Audio.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <utility>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <GL/glu.h>

namespace {
constexpr float PI = 3.1415926535f;
constexpr float BOX_WIDTH = 1.35f;
constexpr float BOX_HEIGHT = 1.00f;
constexpr float BOOK_LENGTH = 1.72f;
constexpr float BOOK_WIDTH = 1.18f;
constexpr float BOOK_HEIGHT = 0.28f;
constexpr float RULER_LENGTH = 4.30f;
constexpr float DESK_LEFT = 1.50f;
constexpr float DESK_TOP = 2.75f;
constexpr float PLAYER_RADIUS = 0.22f;

// Converts angles from degrees, used by input controls, to radians for calculations.
float radians(float degrees) { return degrees * PI / 180.0f; }

// Clamps a value to a range to keep movement or the camera within allowed limits.
float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }

// Snaps an item's position to quarter-unit increments to make placement easier.
float snapQuarter(float v) { return std::round(v * 4.0f) * 0.25f; }

// Small vector operations used by ray intersection tests.
float dot3(const Vec3& a, const Vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 subtract3(const Vec3& a, const Vec3& b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
Vec3 scale3(const Vec3& a, float s) { return {a.x*s, a.y*s, a.z*s}; }
float length3(const Vec3& a) { return std::sqrt(dot3(a,a)); }

// Tests a ray against a sphere and returns the distance to the nearest forward intersection.
bool raySphere(const Vec3& origin, const Vec3& direction, const Vec3& centre, float radius, float& t) {
    const Vec3 oc = subtract3(origin, centre);
    const float b = dot3(oc, direction);
    const float c = dot3(oc, oc) - radius*radius;
    const float discriminant = b*b - c;
    if (discriminant < 0.0f) return false;
    const float nearT = -b - std::sqrt(discriminant);
    const float farT = -b + std::sqrt(discriminant);
    t = nearT >= 0.0f ? nearT : farT;
    return t >= 0.0f;
}
}

// Constructs the game and resets it to its initial state.
Game::Game() {
    restart();
}

// Initializes audio and starts the title-screen music.
void Game::initialize() {
    Audio::initialize();
    Audio::playMusic();
}

// Starts a new game after resetting the items and player.
void Game::beginGame() {
    restart();
    state_ = GameState::Playing;
    Audio::playMusic();
}

// Resets the game state, items, camera, and input keys to their initial values.
void Game::restart() {
    state_ = GameState::Title;
    box_.position = {-5.35f, BOX_HEIGHT * 0.5f, -0.90f};
    box_.yaw = 0.0f;
    box_.pitch = 0.0f;
    book_.position = {-1.45f, BOOK_HEIGHT * 0.5f, -1.65f};
    book_.yaw = 0.0f;
    book_.pitch = 0.0f;
    ruler_.position = {-0.45f, 0.12f, 3.55f};
    ruler_.yaw = 0.0f;
    ruler_.pitch = 0.0f;
    player_ = {-6.15f, 0.0f, 2.15f};
    velocity_ = {0.0f, 0.0f, 0.0f};
    selected_ = ItemType::None;
    keys_.fill(false);
    specialKeys_.fill(false);
    moving_ = false;
    jumping_ = false;
    dragging_ = false;
    rightMouseDown_ = false;
    walkPhase_ = 0.0f;
    coinSpin_ = 0.0f;
    animationTime_ = 0.0f;
    cameraYaw_ = 48.0f;
    cameraPitch_ = 32.0f;
    cameraDistance_ = 17.5f;
}

// Checks whether the book is positioned on top of the box within the allowed tolerance.
bool Game::isBookStacked() const {
    return std::fabs(book_.position.x - box_.position.x) < 0.34f &&
           std::fabs(book_.position.z - box_.position.z) < 0.34f;
}

// Checks whether the box, book, and ruler are positioned to form the required bridge.
bool Game::isBridgeReady() const {
    if (!isBookStacked()) return false;
    const bool boxCorrect = std::fabs(box_.position.x + 4.0f) < 0.46f &&
                            std::fabs(box_.position.z) < 0.42f;
    const bool rulerCorrect = std::fabs(ruler_.position.x + 0.45f) < 0.42f &&
                              std::fabs(ruler_.position.y - 2.01f) < 0.34f &&
                              std::fabs(ruler_.position.z) < 0.36f &&
                              std::fabs(ruler_.pitch - 0.35f) < 0.085f &&
                              std::fabs(ruler_.yaw) < 0.14f;
    return boxCorrect && rulerCorrect;
}

// Returns the next objective based on the current puzzle item arrangement.
std::string Game::objectiveText() const {
    const bool boxCorrect = std::fabs(box_.position.x + 4.0f) < 0.46f &&
                            std::fabs(box_.position.z) < 0.42f;
    if (!boxCorrect) return "STEP 1  Move the box onto the marked floor spot";
    if (!isBookStacked()) return "STEP 2  Place the book on top of the box";
    if (!isBridgeReady()) return "STEP 3  Lift and tilt the ruler to bridge the desk gap";
    return "FINAL STEP  Walk up the ruler and collect the golden coin";
}

// Returns a short hint describing the appropriate action for the current stage.
std::string Game::hintText() const {
    const bool boxCorrect = std::fabs(box_.position.x + 4.0f) < 0.46f &&
                            std::fabs(box_.position.z) < 0.42f;
    if (!boxCorrect) return "Drag the BOX to the glowing floor marker.";
    if (!isBookStacked()) return "Drag the BOOK onto the box. Its cover becomes your next step.";
    if (!isBridgeReady()) return "Drag the RULER into the gap. Select it, then use Q/E for height and T/G for tilt.";
    return "The bridge is ready! Jump onto the book, walk up the ruler, then head to the coin.";
}

// Checks whether the player is within the box's horizontal area, including the player's radius.
bool Game::isInsideBox(float x, float z) const {
    return std::fabs(x - box_.position.x) <= BOX_WIDTH * 0.5f + PLAYER_RADIUS &&
           std::fabs(z - box_.position.z) <= BOX_WIDTH * 0.5f + PLAYER_RADIUS;
}

// Checks whether the player is over the book; it is not a platform until stacked on the box.
bool Game::isInsideBook(float x, float z) const {
    return isBookStacked() &&
           std::fabs(x - book_.position.x) <= BOOK_LENGTH * 0.5f + PLAYER_RADIUS &&
           std::fabs(z - book_.position.z) <= BOOK_WIDTH * 0.5f + PLAYER_RADIUS;
}

// Checks whether the player's coordinates are within the desk surface.
bool Game::isInsideDesk(float x, float z) const {
    return x >= DESK_LEFT - 0.05f && x <= 6.55f && std::fabs(z) <= 1.77f;
}

// Finds the highest surface the player can stand on at the current position.
float Game::supportHeightAt(float x, float z, float maxHeight) const {
    float best = 0.0f; // The room floor is always a support surface.
    const float boxTop = BOX_HEIGHT;
    if (isInsideBox(x, z) && boxTop <= maxHeight) best = std::max(best, boxTop);

    const float bookTop = BOX_HEIGHT + BOOK_HEIGHT;
    if (isInsideBook(x, z) && bookTop <= maxHeight) best = std::max(best, bookTop);

    if (isInsideDesk(x, z) && DESK_TOP <= maxHeight) best = std::max(best, DESK_TOP);

    if (isBridgeReady()) {
        const float half = RULER_LENGTH * 0.5f * std::cos(ruler_.pitch);
        const float left = ruler_.position.x - half;
        const float right = ruler_.position.x + half;
        if (x >= left - 0.08f && x <= right + 0.08f &&
            std::fabs(z - ruler_.position.z) <= 0.46f) {
            // Calculates the sloped ruler surface height at the player's horizontal position.
            const float rampY = ruler_.position.y + std::tan(ruler_.pitch) * (x - ruler_.position.x);
            if (rampY >= best && rampY <= maxHeight) best = rampY;
        }
    }
    return best;
}

// Moves the player across the floor, handles jumping, and checks for coin collection.
void Game::movePlayer(float dt) {
    float dx = 0.0f;
    float dz = 0.0f;
    if (keys_['w'] || keys_['W'] || specialKeys_[GLUT_KEY_UP]) dx += 1.0f;
    if (keys_['s'] || keys_['S'] || specialKeys_[GLUT_KEY_DOWN]) dx -= 1.0f;
    if (keys_['a'] || keys_['A'] || specialKeys_[GLUT_KEY_LEFT]) dz -= 1.0f;
    if (keys_['d'] || keys_['D'] || specialKeys_[GLUT_KEY_RIGHT]) dz += 1.0f;

    moving_ = std::fabs(dx) + std::fabs(dz) > 0.0f;
    if (moving_) {
        // Normalizing the movement direction prevents faster diagonal movement.
        const float mag = std::sqrt(dx*dx + dz*dz);
        dx /= mag;
        dz /= mag;
        const float speed = 3.05f;
        const float oldX = player_.x;
        const float oldZ = player_.z;
        const float nextX = clampf(player_.x + dx * speed * dt, -7.05f, 7.05f);
        const float nextZ = clampf(player_.z + dz * speed * dt, -5.45f, 5.45f);

        auto collidesWithLeg = [&](float x, float z) {
            // Treats desk legs as circular obstacles, while allowing the player to jump over them.
            const std::array<Vec3,4> legs{{{2.05f,0, -1.25f},{5.95f,0,-1.25f},{2.05f,0,1.25f},{5.95f,0,1.25f}}};
            for (const auto& leg : legs) {
                const float ox = x - leg.x;
                const float oz = z - leg.z;
                if (ox*ox + oz*oz < 0.43f*0.43f && player_.y < 2.18f) return true;
            }
            return false;
        };
        // Testing each axis separately allows sliding along a leg instead of stopping completely.
        if (!collidesWithLeg(nextX, player_.z)) player_.x = nextX;
        if (!collidesWithLeg(player_.x, nextZ)) player_.z = nextZ;
        if (std::fabs(player_.x-oldX)+std::fabs(player_.z-oldZ)>0.001f) {
            walkPhase_ += dt * 10.5f;
        }
    }

    const float oldY = player_.y;
    if (keys_[32] && !jumping_) {
        // Allows jumping only when the player is close to a supporting surface.
        const float floorHere = supportHeightAt(player_.x, player_.z, player_.y + 0.12f);
        if (std::fabs(floorHere - player_.y) < 0.18f) {
            velocity_.y = 4.75f;
            jumping_ = true;
                }
        keys_[32] = false;
    }
    updatePlayerHeight(dt, oldY);
    checkWin();
}

// Applies gravity and places the player on the floor or the surface they land on.
void Game::updatePlayerHeight(float dt, float oldY) {
    const float oldFeet = oldY;
    if (jumping_ || velocity_.y < -0.01f) {
        velocity_.y -= 10.2f * dt;
        player_.y += velocity_.y * dt;
        const float landingSurface = supportHeightAt(player_.x, player_.z, oldFeet + 0.10f);
        if (velocity_.y <= 0.0f && oldFeet >= landingSurface - 0.04f && player_.y <= landingSurface) {
            player_.y = landingSurface;
            velocity_.y = 0.0f;
            jumping_ = false;
        }
    } else {
        const float support = supportHeightAt(player_.x, player_.z, player_.y + 0.17f);
        if (std::fabs(support - player_.y) <= 0.19f) {
            player_.y = support;
            velocity_.y = 0.0f;
            jumping_ = false;
        } else {
            velocity_.y -= 10.2f * dt;
            player_.y += velocity_.y * dt;
            if (player_.y <= 0.0f) {
                player_.y = 0.0f;
                velocity_.y = 0.0f;
            }
        }
    }
}

// Ends the game when the player reaches the coin area on the desk.
void Game::checkWin() {
    const float dx = player_.x - 5.25f;
    const float dz = player_.z + 0.28f;
    if (player_.y >= DESK_TOP - 0.16f && dx*dx + dz*dz < 0.62f*0.62f) {
        state_ = GameState::Won;
        selected_ = ItemType::None;
        dragging_ = false;
        Audio::stopMusic();
        Audio::playPickup();
    }
}

// Updates timers, animations, and player movement while limiting the frame time step.
void Game::update(float deltaSeconds) {
    const float dt = clampf(deltaSeconds, 0.0f, 0.04f);
    lastFrameDelta_ = dt;
    animationTime_ += dt;
    coinSpin_ += dt * 95.0f;
    if (coinSpin_ > 360.0f) coinSpin_ -= 360.0f;
    if (state_ == GameState::Playing) movePlayer(dt);
}

// Handles key presses for game states and moving puzzle items.
void Game::keyDown(unsigned char key) {
    if (key == 27) {
        if (state_ == GameState::Playing) state_ = GameState::Paused;
        else if (state_ == GameState::Paused) state_ = GameState::Playing;
        else if (state_ == GameState::Won) beginGame();
            return;
    }
    if (state_ == GameState::Title) {
        if (key == 13 || key == ' ') beginGame();
        return;
    }
    if (state_ == GameState::Won) {
        if (key == 'r' || key == 'R' || key == 13) beginGame();
        return;
    }
    if (state_ == GameState::Paused) {
        if (key == 13 || key == ' ') state_ = GameState::Playing;
        if (key == 'r' || key == 'R') beginGame();
        return;
    }

    const unsigned char lower = static_cast<unsigned char>(std::tolower(key));
    keys_[lower] = true;
    if (key == 32) keys_[32] = true;

    MovableItem* item = nullptr;
    if (selected_ == ItemType::Box) item = &box_;
    if (selected_ == ItemType::Book) item = &book_;
    if (selected_ == ItemType::Ruler) item = &ruler_;
    if (item) {
        if (lower == 'r') item->yaw += radians(15.0f);
        if (selected_ == ItemType::Ruler) {
            if (lower == 't') item->pitch = clampf(item->pitch + radians(4.0f), -0.20f, 0.75f);
            if (lower == 'g') item->pitch = clampf(item->pitch - radians(4.0f), -0.20f, 0.75f);
            if (lower == 'q') item->position.y = clampf(item->position.y + 0.22f, 0.12f, 3.2f);
            if (lower == 'e') item->position.y = clampf(item->position.y - 0.22f, 0.12f, 3.2f);
        }
    }
}

// Records a key release to stop the continuous movement associated with that key.
void Game::keyUp(unsigned char key) {
    const unsigned char lower = static_cast<unsigned char>(std::tolower(key));
    keys_[lower] = false;
    if (key == 32) keys_[32] = false;
}

// Records arrow-key presses in the special-key array.
void Game::specialDown(int key) {
    if (key >= 0 && key < static_cast<int>(specialKeys_.size())) specialKeys_[key] = true;
}

// Records arrow-key releases in the special-key array.
void Game::specialUp(int key) {
    if (key >= 0 && key < static_cast<int>(specialKeys_.size())) specialKeys_[key] = false;
}

// Converts screen coordinates to an intersection point on the world ground plane.
bool Game::screenToGround(int x, int y, float& worldX, float& worldZ) const {
    GLdouble model[16], projection[16];
    GLint viewport[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);
    GLdouble nearX, nearY, nearZ, farX, farY, farZ;
    if (gluUnProject(x, windowHeight_ - y, 0.0, model, projection, viewport, &nearX, &nearY, &nearZ) != GL_TRUE) return false;
    if (gluUnProject(x, windowHeight_ - y, 1.0, model, projection, viewport, &farX, &farY, &farZ) != GL_TRUE) return false;
    const double dy = farY - nearY;
    if (std::fabs(dy) < 1e-7) return false;
    // Finds the intersection along the ray and rejects points behind the camera or too far away.
    const double t = -nearY / dy;
    if (t < 0.0 || t > 1000.0) return false;
    worldX = static_cast<float>(nearX + (farX-nearX)*t);
    worldZ = static_cast<float>(nearZ + (farZ-nearZ)*t);
    return true;
}

// Selects the nearest item intersected by a ray from the cursor into the scene.
bool Game::pickItem(int x, int y, ItemType& item) const {
    GLdouble model[16], projection[16];
    GLint viewport[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);
    GLdouble nx, ny, nz, fx, fy, fz;
    if (gluUnProject(x, windowHeight_ - y, 0.0, model, projection, viewport, &nx, &ny, &nz) != GL_TRUE ||
        gluUnProject(x, windowHeight_ - y, 1.0, model, projection, viewport, &fx, &fy, &fz) != GL_TRUE) return false;
    Vec3 origin{static_cast<float>(nx),static_cast<float>(ny),static_cast<float>(nz)};
    Vec3 direction{static_cast<float>(fx-nx),static_cast<float>(fy-ny),static_cast<float>(fz-nz)};
    const float len = length3(direction);
    if (len < 1e-6f) return false;
    direction = scale3(direction,1.0f/len);

    Vec3 bookCentre = book_.position;
    if (isBookStacked()) bookCentre.y = BOX_HEIGHT + BOOK_HEIGHT*0.5f;
    const std::array<std::pair<ItemType,std::pair<Vec3,float>>,3> candidates{{
        {ItemType::Box,{box_.position,1.05f}},
        {ItemType::Book,{bookCentre,1.0f}},
        {ItemType::Ruler,{ruler_.position,2.45f}}
    }};
    float bestT = 1e9f;
    item = ItemType::None;
    for (const auto& candidate : candidates) {
        float t = 0.0f;
        if (raySphere(origin,direction,candidate.second.first,candidate.second.second,t) && t < bestT) {
            bestT = t;
            item = candidate.first;
        }
    }
    return item != ItemType::None;
}

// Moves the selected item onto the world ground, snapping and clamping its position.
void Game::moveSelectedTo(int x, int y) {
    float wx, wz;
    if (!screenToGround(x,y,wx,wz)) return;
    wx = clampf(snapQuarter(wx),-6.5f,6.5f);
    wz = clampf(snapQuarter(wz),-4.9f,4.9f);
    if (selected_ == ItemType::Box) {
        box_.position.x = wx;
        box_.position.z = wz;
    } else if (selected_ == ItemType::Book) {
        book_.position.x = wx;
        book_.position.z = wz;
    } else if (selected_ == ItemType::Ruler) {
        ruler_.position.x = wx;
        ruler_.position.z = wz;
    }
}

// Handles mouse buttons for zooming, orbiting the camera, dragging items, and UI controls.
void Game::mouseButton(int button, int state, int x, int y) {
    const int glY = windowHeight_ - y;
    if (button == 3 && state == GLUT_DOWN) { cameraDistance_ = clampf(cameraDistance_ - 0.7f, 10.0f, 25.0f); return; }
    if (button == 4 && state == GLUT_DOWN) { cameraDistance_ = clampf(cameraDistance_ + 0.7f, 10.0f, 25.0f); return; }

    if (button == GLUT_RIGHT_BUTTON) {
        rightMouseDown_ = (state == GLUT_DOWN);
        lastMouseX_ = x;
        lastMouseY_ = y;
        return;
    }
    if (button != GLUT_LEFT_BUTTON) return;

    if (state == GLUT_DOWN) {
        if (state_ == GameState::Title) {
            if (x > windowWidth_/2-135 && x < windowWidth_/2+135 && glY > windowHeight_/2-118 && glY < windowHeight_/2-40) beginGame();
            return;
        }
        if (state_ == GameState::Paused) {
            if (glY > windowHeight_/2-42 && glY < windowHeight_/2+28) state_ = GameState::Playing;
            else if (glY > windowHeight_/2-100 && glY < windowHeight_/2-52) beginGame();
            return;
        }
        if (state_ == GameState::Won) {
            if (glY > windowHeight_/2-92 && glY < windowHeight_/2-22) beginGame();
            return;
        }
        ItemType picked = ItemType::None;
        if (pickItem(x,y,picked)) {
            selected_ = picked;
            dragging_ = true;
                    moveSelectedTo(x,y);
        } else {
            selected_ = ItemType::None;
            dragging_ = false;
        }
    } else {
        dragging_ = false;
    }
}

// Updates the camera angle or dragged item's position based on the held mouse button.
void Game::mouseMove(int x, int y) {
    if (rightMouseDown_) {
        const int dx = x - lastMouseX_;
        const int dy = y - lastMouseY_;
        cameraYaw_ += dx * 0.35f;
        cameraPitch_ = clampf(cameraPitch_ - dy * 0.25f, 17.0f, 65.0f);
        lastMouseX_ = x;
        lastMouseY_ = y;
    } else if (dragging_ && state_ == GameState::Playing) {
        moveSelectedTo(x,y);
    }
}

// Stores the window dimensions, ensuring neither dimension is zero.
void Game::reshape(int width, int height) {
    windowWidth_ = std::max(1,width);
    windowHeight_ = std::max(1,height);
}
