#include "MatchRecorder.h"

namespace
{
    void WriteWString(std::ofstream& out, const std::wstring& str)
    {
        const uint32_t len = static_cast<uint32_t>(str.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0)
            out.write(reinterpret_cast<const char*>(str.data()), len * sizeof(wchar_t));
    }

    bool ReadWString(std::ifstream& in, std::wstring& outStr)
    {
        uint32_t len = 0;
        if (!in.read(reinterpret_cast<char*>(&len), sizeof(len)))
            return false;

        outStr.resize(len);
        if (len > 0 && !in.read(reinterpret_cast<char*>(outStr.data()), len * sizeof(wchar_t)))
            return false;

        return true;
    }

    void WriteShips(std::ofstream& out, const std::vector<Ship>& ships)
    {
        const uint32_t count = static_cast<uint32_t>(ships.size());
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const Ship& s : ships)
        {
            out.write(reinterpret_cast<const char*>(&s.length), sizeof(s.length));
            out.write(reinterpret_cast<const char*>(&s.bow), sizeof(s.bow));
            out.write(reinterpret_cast<const char*>(&s.orientation), sizeof(s.orientation));
        }
    }

    bool ReadShips(std::ifstream& in, std::vector<Ship>& outShips)
    {
        uint32_t count = 0;
        if (!in.read(reinterpret_cast<char*>(&count), sizeof(count)))
            return false;

        outShips.resize(count);
        for (uint32_t i = 0; i < count; ++i)
        {
            in.read(reinterpret_cast<char*>(&outShips[i].length), sizeof(outShips[i].length));
            in.read(reinterpret_cast<char*>(&outShips[i].bow), sizeof(outShips[i].bow));
            in.read(reinterpret_cast<char*>(&outShips[i].orientation), sizeof(outShips[i].orientation));
            outShips[i].hits = 0;
        }
        return in.good();
    }
}

bool MatchRecorder::SaveReplay(const MatchReplayData& data, std::wstring& outFilePath)
{
    std::error_code ec;
    std::filesystem::create_directories("replays", ec);

    const auto now = std::chrono::system_clock::now();
    const auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    const std::filesystem::path filePath = std::filesystem::path("replays") / ("match_" + std::to_string(timestamp) + ".sb");

    std::ofstream out(filePath, std::ios::binary);
    if (!out.is_open())
        return false;

    const uint32_t magic = 0x53425250; // "SBRP"
    out.write(reinterpret_cast<const char*>(&magic), sizeof(magic));

    WriteWString(out, data.title);
    WriteWString(out, data.player1Name);
    WriteWString(out, data.player2Name);
    WriteWString(out, data.winnerName);

    WriteShips(out, data.player1Ships);
    WriteShips(out, data.player2Ships);

    const uint32_t actionCount = static_cast<uint32_t>(data.actions.size());
    out.write(reinterpret_cast<const char*>(&actionCount), sizeof(actionCount));
    for (const ReplayAction& act : data.actions)
    {
        out.write(reinterpret_cast<const char*>(&act.shooterIndex), sizeof(act.shooterIndex));
        out.write(reinterpret_cast<const char*>(&act.target), sizeof(act.target));
        out.write(reinterpret_cast<const char*>(&act.result), sizeof(act.result));
    }

    outFilePath = filePath.wstring();
    return out.good();
}

std::vector<std::filesystem::path> MatchRecorder::GetSavedReplays()
{
    std::vector<std::filesystem::path> result;
    std::error_code ec;

    if (!std::filesystem::exists("replays", ec))
        return result;

    for (const auto& entry : std::filesystem::directory_iterator("replays", ec))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".sb")
            result.push_back(entry.path());
    }

    std::sort(result.rbegin(), result.rend());
    return result;
}

std::optional<MatchReplayData> MatchRecorder::LoadReplay(const std::filesystem::path& filePath)
{
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open())
        return std::nullopt;

    uint32_t magic = 0;
    if (!in.read(reinterpret_cast<char*>(&magic), sizeof(magic)) || magic != 0x53425250)
        return std::nullopt;

    MatchReplayData data;
    if (!ReadWString(in, data.title) ||
        !ReadWString(in, data.player1Name) ||
        !ReadWString(in, data.player2Name) ||
        !ReadWString(in, data.winnerName))
        return std::nullopt;

    if (!ReadShips(in, data.player1Ships) || !ReadShips(in, data.player2Ships))
        return std::nullopt;

    uint32_t actionCount = 0;
    if (!in.read(reinterpret_cast<char*>(&actionCount), sizeof(actionCount)))
        return std::nullopt;

    data.actions.resize(actionCount);
    for (uint32_t i = 0; i < actionCount; ++i)
    {
        in.read(reinterpret_cast<char*>(&data.actions[i].shooterIndex), sizeof(data.actions[i].shooterIndex));
        in.read(reinterpret_cast<char*>(&data.actions[i].target), sizeof(data.actions[i].target));
        in.read(reinterpret_cast<char*>(&data.actions[i].result), sizeof(data.actions[i].result));
    }

    if (!in.good() && !in.eof())
        return std::nullopt;

    return data;
}