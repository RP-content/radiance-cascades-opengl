//
// Created by rober on 16.02.2026.
//

#ifndef GI_RADIANCECASCADE_LOGGER_H
#define GI_RADIANCECASCADE_LOGGER_H
#include <string>
#include <vector>
#include <source_location>
#include <chrono>

namespace grc::core
{
    enum class LogLevel : uint8_t
    {
        Debug = 0,
        Info = 1,
        Warning = 2,
        Error = 3
    };

    class Logger
    {
    public:
        struct LogEntry
        {
            LogLevel level;
            std::string timestamp;
            std::string file;
            int line;
            std::string message;
        };

        static void log(LogLevel level,
                       const std::string& message,
                       const std::source_location& location = std::source_location::current());

        static void enableConsole(bool enable) { s_consoleEnabled = enable; }
        static void enableImGui(bool enable) { s_imguiEnabled = enable; }

        static const std::vector<LogEntry>& getEntries() { return s_entries; }
        static void clear() { s_entries.clear(); }
        static const char* getLevelName(LogLevel level);

    private:
        static std::string getCurrentTimestamp();
        static std::string getFileName(const std::string& path);
        static const char* getLevelColor(LogLevel level);


        static std::vector<LogEntry> s_entries;
        static bool s_consoleEnabled;
        static bool s_imguiEnabled;
    };

} // grc

#endif //GI_RADIANCECASCADE_LOGGER_H