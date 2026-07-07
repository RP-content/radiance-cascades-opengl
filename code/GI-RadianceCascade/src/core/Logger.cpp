//
// Created by rober on 16.02.2026.
//

#include "Logger.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <filesystem>

#ifdef _WIN32
    #include <windows.h>
#endif


namespace grc::core
{
    // Static member initialization
    std::vector<Logger::LogEntry> Logger::s_entries;
    bool Logger::s_consoleEnabled = true;
    bool Logger::s_imguiEnabled = false;

    void Logger::log(LogLevel level,
                    const std::string& message,
                    const std::source_location& location)
    {
        // Create entry
        LogEntry entry;
        entry.level = level;
        entry.timestamp = getCurrentTimestamp();
        entry.file = getFileName(location.file_name());
        entry.line = location.line();
        entry.message = message;

        // Store entry
        s_entries.push_back(entry);

        // Console output
        if (s_consoleEnabled)
        {
            #ifdef _WIN32
                // Enable ANSI colors on Windows (Windows 10+)
                static bool colorsInitialized = false;
                if (!colorsInitialized)
                {
                    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
                    DWORD mode;
                    GetConsoleMode(hOut, &mode);
                    SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
                    colorsInitialized = true;
                }
            #endif

            std::cout << getLevelColor(level)
                     << "[" << std::setw(7) << std::left << getLevelName(level) << "]"
                     << "\033[0m"  // Reset color
                     << " | "
                     << entry.timestamp
                     << " | "
                     << std::setw(20) << std::left << entry.file
                     << " | "
                     << "L" << std::setw(4) << std::left << entry.line
                     << " | "
                     << entry.message
                     << "\n";
        }

        // ImGui rendering happens in separate window class
    }

    std::string Logger::getCurrentTimestamp()
    {
        using namespace std::chrono;

        auto now = system_clock::now();
        auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
        auto timer = system_clock::to_time_t(now);

        std::tm bt{};
        #ifdef _WIN32
            localtime_s(&bt, &timer);
        #else
            localtime_r(&timer, &bt);
        #endif

        std::ostringstream oss;
        oss << std::put_time(&bt, "%H:%M:%S");
        oss << '.' << std::setfill('0') << std::setw(3) << ms.count();

        return oss.str();
    }

    std::string Logger::getFileName(const std::string& path)
    {
        std::filesystem::path p(path);
        return p.filename().string();
    }

    const char* Logger::getLevelColor(LogLevel level)
    {
        switch (level)
        {
            case LogLevel::Debug:   return "\033[37m";  // White
            case LogLevel::Info:    return "\033[32m";  // Green
            case LogLevel::Warning: return "\033[33m";  // Yellow
            case LogLevel::Error:   return "\033[31m";  // Red
            default:                return "\033[0m";   // Reset
        }
    }

    const char* Logger::getLevelName(LogLevel level)
    {
        switch (level)
        {
            case LogLevel::Debug:   return "DEBUG";
            case LogLevel::Info:    return "INFO";
            case LogLevel::Warning: return "WARNING";
            case LogLevel::Error:   return "ERROR";
            default:                return "UNKNOWN";
        }
    }


} // grc