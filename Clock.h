class Clock
{
private:
    unsigned int m_LastTime = 0;
    int m_Interval = 0;
public:
    Clock(int interval) : m_LastTime(millis()), m_Interval(interval) {}

    template<typename Ret_t, typename T, typename... Args_t>
    Ret_t TryCall(const T& callable, Args_t&&... args)
    {
        unsigned int current = millis();
        if (current - m_LastTime < m_Interval)
            return Ret_t{};

        m_LastTime = current;
        return callable(static_cast<Args_t&&>(args)...);
    }

    template<typename T, typename... Args_t>
    void TryCall(const T& callable, Args_t&&... args)
    {
        unsigned int current = millis();
        if (current - m_LastTime < m_Interval)
            return;

        m_LastTime = current;
        callable(static_cast<Args_t&&>(args)...);
    }
};