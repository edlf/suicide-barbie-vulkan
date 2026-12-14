#include "PlaybackWindow.h"

#include <imgui.h>
#include <stdio.h>

namespace
{
float const WindowWidth = 340.0f;
float const WindowHeight = 520.0f;
float const MaximumSpeed = 4.0f;
} // namespace

namespace debug
{

PlaybackWindow::PlaybackWindow() : mLoopScene(false), mLoopedScene(0)
{
}

void PlaybackWindow::draw(Playback &playback)
{
    keepLooping(playback);
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(WindowWidth, WindowHeight), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Demo"))
    {
        drawTransport(playback);
        drawTimeline(playback);
        drawSpeed(playback);
        ImGui::Separator();
        drawSceneList(playback);
    }
    ImGui::End();
}

void PlaybackWindow::drawTransport(Playback &playback)
{
    if (ImGui::Button("|<"))
    {
        playback.jumpTo(0.0);
    }
    ImGui::SameLine();
    if (ImGui::Button("-1 s"))
    {
        playback.jumpTo(playback.time() - 1.0);
    }
    ImGui::SameLine();
    if (ImGui::Button("-1/30"))
    {
        playback.jumpTo(playback.time() - 1.0 / 30.0);
    }
    ImGui::SameLine();
    if (ImGui::Button(playback.paused() ? "Play" : "Pause", ImVec2(60.0f, 0.0f)))
    {
        playback.togglePause();
    }
    ImGui::SameLine();
    if (ImGui::Button("+1/30"))
    {
        playback.jumpTo(playback.time() + 1.0 / 30.0);
    }
    ImGui::SameLine();
    if (ImGui::Button("+1 s"))
    {
        playback.jumpTo(playback.time() + 1.0);
    }
}

void PlaybackWindow::drawTimeline(Playback &playback)
{
    float time = static_cast<float>(playback.time());
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::SliderFloat("##time", &time, 0.0f, static_cast<float>(playback.length()), "%.2f s"))
    {
        playback.jumpTo(time);
    }
    size_t const scene = currentScene(playback);
    ImGui::Text("scene %s, %.2f s in", playback.sceneName(scene).c_str(), playback.time() - playback.sceneStart(scene));
}

void PlaybackWindow::drawSpeed(Playback &playback)
{
    float speed = static_cast<float>(playback.speed());
    ImGui::SetNextItemWidth(WindowWidth - 120.0f);
    if (ImGui::SliderFloat("speed", &speed, 0.0f, MaximumSpeed, "%.2fx"))
    {
        playback.setSpeed(speed);
    }
    ImGui::SameLine();
    if (ImGui::Button("1x"))
    {
        playback.setSpeed(1.0);
    }
    if (ImGui::Checkbox("loop the scene", &mLoopScene))
    {
        mLoopedScene = currentScene(playback);
    }
}

void PlaybackWindow::drawSceneList(Playback &playback)
{
    size_t const current = currentScene(playback);
    if (!ImGui::BeginChild("scenes"))
    {
        ImGui::EndChild();
        return;
    }
    for (size_t scene = 0; scene < playback.sceneCount(); ++scene)
    {
        ImGui::PushID(static_cast<int>(scene));
        char label[96];
        snprintf(label, sizeof(label), "%7.2f  %s", playback.sceneStart(scene), playback.sceneName(scene).c_str());
        if (ImGui::Selectable(label, scene == current))
        {
            selectScene(playback, scene);
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void PlaybackWindow::selectScene(Playback &playback, size_t scene)
{
    playback.jumpTo(playback.sceneStart(scene));
    mLoopedScene = scene;
}

// back to the start of the looped scene once the next one would begin
void PlaybackWindow::keepLooping(Playback &playback)
{
    if (mLoopScene && playback.time() >= sceneEnd(playback, mLoopedScene))
    {
        playback.jumpTo(playback.sceneStart(mLoopedScene));
    }
}

size_t PlaybackWindow::currentScene(Playback const &playback) const
{
    size_t current = 0;
    for (size_t scene = 0; scene < playback.sceneCount(); ++scene)
    {
        if (playback.sceneStart(scene) <= playback.time())
        {
            current = scene;
        }
    }
    return current;
}

double PlaybackWindow::sceneEnd(Playback const &playback, size_t scene) const
{
    return (scene + 1 < playback.sceneCount()) ? playback.sceneStart(scene + 1) : playback.length();
}

} // namespace debug
