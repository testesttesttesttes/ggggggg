#pragma once
#include "../Graphics/ConsoleRenderer.h"
#include "../Input/ConsoleInput.h"

class Application
{
private:
    std::unique_ptr<ConsoleRenderer> m_Renderer;
    std::unique_ptr<ConsoleInput> m_Input;
    bool m_IsRunning = false;
    uint32_t m_TargetFps = 60;

public:
    virtual ~Application() = default;

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int Run();

protected:
    Application(int16_t width, int16_t height, std::wstring_view title = L"Sea Battle");
    explicit Application(std::wstring_view title = L"Sea Battle");
    Application(bool fullscreen, std::wstring_view title = L"Sea Battle");

    virtual bool OnInit() { return true; }
    virtual void OnEvent(const Event& event) = 0;
    virtual void OnUpdate(float deltaTime) = 0;
    virtual void OnRender(ConsoleRenderer& renderer) = 0;
    virtual void OnShutdown() {}

    void Quit() noexcept { m_IsRunning = false; }
    void SetTargetFps(uint32_t fps) noexcept { m_TargetFps = fps; }

    [[nodiscard]]
    ConsoleRenderer& GetRenderer() noexcept { return *m_Renderer; }

    [[nodiscard]]
    ConsoleInput& GetInput() noexcept { return *m_Input; }

    [[nodiscard]]
    const ConsoleRenderer& GetRenderer() const noexcept { return *m_Renderer; }

private:
    bool InitializeCore();
    void ProcessEvents();
    void LimitFrameRate(std::chrono::steady_clock::time_point frameStart) const;
};