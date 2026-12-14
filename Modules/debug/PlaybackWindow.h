#ifndef DEBUG_PLAYBACK_WINDOW_H_
#define DEBUG_PLAYBACK_WINDOW_H_

#include "Playback.h"

namespace debug
{
  // The ImGui window for watching the demo: pause, step, seek, speed, the scene list to jump to a scene,
  // and looping the current scene.
class PlaybackWindow
{
  public:
    PlaybackWindow();

    // into the current ImGui frame
    void draw(Playback &playback);

  private:
    void drawTransport(Playback &playback);
    void drawTimeline(Playback &playback);
    void drawSpeed(Playback &playback);
    void drawSceneList(Playback &playback);
    void selectScene(Playback &playback, size_t scene);
    void keepLooping(Playback &playback);

    size_t currentScene(Playback const &playback) const;
    double sceneEnd(Playback const &playback, size_t scene) const;

    bool mLoopScene;
    size_t mLoopedScene;
};
} // namespace debug

#endif // DEBUG_PLAYBACK_WINDOW_H_
