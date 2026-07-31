#ifndef LBNFLOGGER_HH
#define LBNFLOGGER_HH 1

#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <mutex>
#include <set>
#include <sstream>
#include <string>

// Log severity levels, ordered from least to most severe.
enum class LogLevel : int
{
    kDebug = 0,
    kInfo  = 1,
    kWarn  = 2,
    kError = 3
};

// Simple logger that also capture G4cout, G4cerr, cout and cerr
// Usage:
//   LOG_INFO  << "Beam energy = " << energy << " GeV";
//   LOG_DEBUG << "Geometry constructed.";
//   ...
class LBNFLogger
{
  public:
    static LBNFLogger& Instance();

    LBNFLogger(const LBNFLogger&)            = delete;
    LBNFLogger& operator=(const LBNFLogger&) = delete;

    // --- Filtering configuration ---
    void SetMinLevel(LogLevel level);
    void SetEnabledLevels(std::initializer_list<LogLevel> levels);
    void EnableLevel(LogLevel level);
    void DisableLevel(LogLevel level);
    bool IsEnabled(LogLevel level) const;

    // --- Sinks / formatting ---
    void SetLogFile(const std::string& path, bool append = false);
    void UseColor(bool enable);
    void ShowTimestamp(bool enable);

    // --- Logging entry points ---

    // Normal logging call, used by the LOG_* macros below.
    void Log(LogLevel level, const std::string& message,
              const char* file = nullptr, int line = 0);

    // For piping raw external output (std::cout/cerr, G4cout/G4cerr) at a
    // fixed level. Strips a trailing newline if present and ignores
    // empty/whitespace-only chunks.
    void LogRaw(LogLevel level, const std::string& text);

    static const char* LevelName(LogLevel level);
    static LogLevel LevelEnum(std::string str);
  private:
    LBNFLogger()  = default;
    ~LBNFLogger() = default;

    void Write(LogLevel level, const std::string& message,
               const char* file, int line);

    enum class Mode
    {
        kThreshold,
        kExplicit
    };

    mutable std::mutex mutex_;
    Mode mode_          = Mode::kThreshold;
    LogLevel minLevel_  = LogLevel::kDebug;
    std::set<LogLevel> enabledLevels_ = {LogLevel::kDebug, LogLevel::kInfo,
                                          LogLevel::kWarn, LogLevel::kError};
    std::ofstream fileStream_;
    bool useColor_       = true;
    bool showTimestamp_  = true;
};

class LogMessage
{
  public:
    LogMessage(LogLevel level, const char* file, int line)
        : level_(level), file_(file), line_(line)
    {
    }

    ~LogMessage() { LBNFLogger::Instance().Log(level_, stream_.str(), file_, line_); }

    template <typename T>
    LogMessage& operator<<(const T& value)
    {
        stream_ << value;
        return *this;
    }

    // Support io manipulators such as std::endl / std::hex.
    LogMessage& operator<<(std::ostream& (*manip)(std::ostream&))
    {
        stream_ << manip;
        return *this;
    }

  private:
    LogLevel level_;
    const char* file_;
    int line_;
    std::ostringstream stream_;
};

#define LOG_DEBUG LogMessage(LogLevel::kDebug, __FILE_NAME__, __LINE__)
#define LOG_INFO LogMessage(LogLevel::kInfo, __FILE_NAME__, __LINE__)
#define LOG_WARN LogMessage(LogLevel::kWarn, __FILE_NAME__, __LINE__)
#define LOG_ERROR LogMessage(LogLevel::kError, __FILE_NAME__, __LINE__)

#endif
