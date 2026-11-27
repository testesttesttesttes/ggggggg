#include "Application.h"

namespace
{
    std::atomic<bool> g_ConsoleCloseRequested = false;

    BOOL WINAPI HandleConsoleCtrl(DWORD ctrlType)
    {
        if (ctrlType == CTRL_CLOSE_EVENT || ctrlType == CTRL_C_EVENT)
        {
            g_ConsoleCloseRequested.store(true, std::memory_order_relaxed);
            return TRUE;
        }
        return FALSE;
    }
}

Application::Application(int16_t width, int16_t height, std::wstring_view title)
    : m_Renderer(std::make_unique<ConsoleRenderer>(width, height, title))
    , m_Input(std::make_unique<ConsoleInput>())
{
}

Application::Application(std::wstring_view title)
    : m_Renderer(std::make_unique<ConsoleRenderer>(title))
    , m_Input(std::make_unique<ConsoleInput>())
{
}

Application::Application(bool fullscreen, std::wstring_view title)
    : m_Renderer(std::make_unique<ConsoleRenderer>(fullscreen, title))
    , m_Input(std::make_unique<ConsoleInput>())
{
}

int Application::Run()
{
    if (!InitializeCore())
        return -1;

    if (!OnInit())
        return -1;

    m_IsRunning = true;
    auto lastTime = std::chrono::steady_clock::now();

    while (m_IsRunning)
    {
        if (g_ConsoleCloseRequested.load(std::memory_order_relaxed))
        {
            Quit();
            break;
        }

        const auto frameStart = std::chrono::steady_clock::now();
        const float deltaTime = std::chrono::duration<float>(frameStart - lastTime).count();
        lastTime = frameStart;

        ProcessEvents();
        if (!m_IsRunning)
            break;

        OnUpdate(deltaTime);

        m_Renderer->Clear();
        OnRender(*m_Renderer);
        m_Renderer->Present();

        LimitFrameRate(frameStart);
    }

    OnShutdown();
    return 0;
}

bool Application::InitializeCore()
{
    if (!m_Renderer || !m_Renderer->IsValid())
        return false;

    if (!m_Input || !m_Input->IsValid())
        return false;

    g_ConsoleCloseRequested.store(false, std::memory_order_relaxed);
    ::SetConsoleCtrlHandler(&HandleConsoleCtrl, TRUE);
    return true;
}

void Application::ProcessEvents()
{
    while (std::optional<Event> event = m_Input->PollEvent())
    {
        if (event->Is<Event::Closed>())
        {
            Quit();
            return;
        }

        OnEvent(*event);
    }
}

void Application::LimitFrameRate(std::chrono::steady_clock::time_point frameStart) const
{
    if (m_TargetFps == 0)
        return;

    const auto targetDuration = std::chrono::microseconds(1'000'000 / m_TargetFps);
    const auto elapsed = std::chrono::steady_clock::now() - frameStart;

    if (elapsed < targetDuration)
    {
        const auto sleepMs = std::chrono::duration_cast<std::chrono::milliseconds>(targetDuration - elapsed).count();
        if (sleepMs > 0)
            ::Sleep(static_cast<DWORD>(sleepMs));
    }
}