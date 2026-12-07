// Declares game states, items, and the interface to the game logic.
#pragma once

#include <array>
#include <string>

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

enum class GameState { Title, Playing, Paused, Won };
enum class ItemType { None, Box, Book, Ruler };

struct MovableItem {
    Vec3 position{}; // Centre of the item.
    float yaw = 0.0f;
    float pitch = 0.0f;
};

class Game {
public:
    Game();
    void initialize();
    void update(float deltaSeconds);

    void keyDown(unsigned char key);
    void keyUp(unsigned char key);
    void specialDown(int key);
    void specialUp(int key);
    void mouseButton(int button, int state, int x, int y);
    void mouseMove(int x, int y);
    void reshape(int width, int height);

    GameState state() const { return state_; }
    const MovableItem& box() const { return box_; }
    const MovableItem& book() const { return book_; }
    const MovableItem& ruler() const { return ruler_; }
    Vec3 playerPosition() const { return player_; }
    ItemType selectedItem() const { return selected_; }
    float walkPhase() const { return walkPhase_; }
    float coinSpin() const { return coinSpin_; }
    float animationTime() const { return animationTime_; }
    bool isBookStacked() const;
    bool isBridgeReady() const;
    std::string objectiveText() const;
    std::string hintText() const;
    int windowWidth() const { return windowWidth_; }
    int windowHeight() const { return windowHeight_; }
    float cameraYaw() const { return cameraYaw_; }
    float cameraPitch() const { return cameraPitch_; }
    float cameraDistance() const { return cameraDistance_; }
    bool isMoving() const { return moving_; }
    bool isJumping() const { return jumping_; }

private:
    GameState state_ = GameState::Title;
    MovableItem box_{};
    MovableItem book_{};
    MovableItem ruler_{};
    Vec3 player_{-6.0f, 0.0f, 2.1f};
    Vec3 velocity_{};
    ItemType selected_ = ItemType::None;
    std::array<bool, 256> keys_{};
    std::array<bool, 256> specialKeys_{};
    bool moving_ = false;
    bool jumping_ = false;
    bool dragging_ = false;
    bool rightMouseDown_ = false;
    int lastMouseX_ = 0;
    int lastMouseY_ = 0;
    int windowWidth_ = 1280;
    int windowHeight_ = 800;
    float cameraYaw_ = 48.0f;
    float cameraPitch_ = 32.0f;
    float cameraDistance_ = 17.5f;
    float walkPhase_ = 0.0f;
    float coinSpin_ = 0.0f;
    float animationTime_ = 0.0f;
    float lastFrameDelta_ = 0.0f;

    void beginGame();
    void restart();
    void movePlayer(float dt);
    void updatePlayerHeight(float dt, float oldY);
    float supportHeightAt(float x, float z, float maxHeight) const;
    bool isInsideBox(float x, float z) const;
    bool isInsideBook(float x, float z) const;
    bool isInsideDesk(float x, float z) const;
    bool pickItem(int x, int y, ItemType& item) const;
    bool screenToGround(int x, int y, float& worldX, float& worldZ) const;
    void moveSelectedTo(int x, int y);
    void checkWin();
};

extern Game gGame;
