#include "GameConfig.h"

bool GameConfig::SaveToFile(std::string_view filePath) const
{
    std::ofstream out(filePath.data());
    if (!out.is_open())
        return false;

    out << "consoleWidth=" << consoleWidth << "\n";
    out << "consoleHeight=" << consoleHeight << "\n";
    out << "botDifficulty=" << botDifficulty << "\n";
    out << "enableMatchRecording=" << (enableMatchRecording ? 1 : 0) << "\n";
    out << "enableMouseInput=" << (enableMouseInput ? 1 : 0) << "\n";

    return out.good();
}

bool GameConfig::LoadFromFile(std::string_view filePath)
{
    std::ifstream in(filePath.data());
    if (!in.is_open())
        return false;

    std::string line;
    while (std::getline(in, line))
    {
        const size_t eqPos = line.find('=');
        if (eqPos == std::string::npos)
            continue;

        const std::string key = line.substr(0, eqPos);
        const std::string val = line.substr(eqPos + 1);
        const int parsed = std::atoi(val.c_str());

        if (key == "consoleWidth")
            consoleWidth = static_cast<int16_t>(std::clamp(parsed, 90, 140));
        else if (key == "consoleHeight")
            consoleHeight = static_cast<int16_t>(std::clamp(parsed, 27, 45));
        else if (key == "botDifficulty")
            botDifficulty = std::clamp(parsed, 1, 5);
        else if (key == "enableMatchRecording")
            enableMatchRecording = (parsed != 0);
        else if (key == "enableMouseInput")
            enableMouseInput = (parsed != 0);
    }

    return true;
}