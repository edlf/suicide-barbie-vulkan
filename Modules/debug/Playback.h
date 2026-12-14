#ifndef DEBUG_PLAYBACK_H_
#define DEBUG_PLAYBACK_H_

#include <stddef.h>
#include <string>

namespace debug
{
  // What the playback window controls: the demo's clock and its scenes. The application implements it.
class Playback
{
  public:
    virtual ~Playback()
    {
    }

    virtual double time() const = 0;
    virtual double length() const = 0;
    virtual bool paused() const = 0;
    virtual void togglePause() = 0;
    virtual double speed() const = 0;
    virtual void setSpeed(double speed) = 0;
    // continues from there as if the demo had played up to it
    virtual void jumpTo(double seconds) = 0;

    // the scenes of the timeline, in the order they start
    virtual size_t sceneCount() const = 0;
    virtual std::string const &sceneName(size_t scene) const = 0;
    virtual double sceneStart(size_t scene) const = 0;
};
} // namespace debug

#endif // DEBUG_PLAYBACK_H_
