enum PinType : uint8_t
{
    PT_NONE = 0,
    PT_INPUT = 1,
    PT_OUTPUT = 2,
    PT_TYPE_NUM
};

class DigitalPin
{
private:
    int m_Pin = 0;
    unsigned char m_Level = 0;
    PinType m_Type = PT_NONE;
public:
    DigitalPin() = default;

    void Initialize(int pin, unsigned char level)
    {
        m_Pin = pin;
        m_Level = level;
        m_Type = PT_OUTPUT;
        pinMode(pin, OUTPUT);
        digitalWrite(pin, level);
    }

    void Initialize(int pin)
    {
        m_Pin = pin;
        m_Type = PT_INPUT;
        pinMode(pin, INPUT);
    }

    int GetPin() { return m_Pin; }

    void SetLevel(unsigned char level)
    {
        if (m_Level == level || m_Type != PT_OUTPUT)
            return;

        m_Level = level;
        digitalWrite(m_Pin, level);
    }

    unsigned char GetLevel() const
    {
        if (m_Type == PT_OUTPUT)
            return m_Level;
        else
            return digitalRead(m_Pin);
    }

    void Reset()
    {
        if (m_Level == 0 || m_Type != PT_OUTPUT)
            return;

        m_Level = 0;
        digitalWrite(m_Pin, 0);
    }
};
