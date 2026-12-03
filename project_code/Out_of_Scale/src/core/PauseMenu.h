#pragma once

#include <functional>

struct GLFWwindow;

class PauseMenu {
public:
    PauseMenu() = default;
    PauseMenu(const PauseMenu&) = delete;
    PauseMenu& operator=(const PauseMenu&) = delete;
    ~PauseMenu();

    bool initialize();
    bool showEnding(GLFWwindow* window, bool (*updateWindow)(GLFWwindow*));
    bool showTitle(GLFWwindow* window, bool (*restoreFullscreen)(GLFWwindow*),
                   const std::function<bool(int)>& selectRoom);
    bool drawSchoolEntrance(GLFWwindow* window, int width, int height, float progress);
    void drawDoorLight(float opacity) const;
    // Ending credits over the dark final screen; progress runs 0..1 over the roll.
    void drawCredits(int width, int height, float progress);
    void gradeScene(int width, int height);
    bool isPaused() const;
    bool showingControls() const { return paused_ && showingControls_; }
    void setPaused(bool paused);
    bool keyPressed(GLFWwindow* window, int key);
    void click(GLFWwindow* window);
    void draw(GLFWwindow* window, int width, int height);

private:
    void activate(GLFWwindow* window, int row);
    void drawMenu(GLFWwindow* window, int width, int height, unsigned int texture, bool title,
                  bool quitSelected = false, float entrance = -1.0f) const;
    bool paused_ = false;
    bool showingControls_ = false;
    int selected_ = 0;
    int paintedSelected_ = 0;
    bool paintedControls_ = false;
    bool primeCursor_ = true;
    double cursorX_ = -1.0;
    double cursorY_ = -1.0;
    unsigned int program_ = 0;
    unsigned int vertexArray_ = 0;
    unsigned int texture_ = 0;
    unsigned int titleTexture_ = 0;
    unsigned int creditsTexture_ = 0;
    int doorLightLocation_ = -1;
    int creditsLocation_ = -1;
    int entranceLocation_ = -1;
    unsigned int sceneTextures_[2]{};
    int sceneWidth_=0, sceneHeight_=0;
    int gradeLocation_=-1;
    int panelLocation_ = -1;
    int heightLocation_ = -1;
    int markerLocation_ = -1;
    int pauseLayerLocation_ = -1;
};
