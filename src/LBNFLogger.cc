#include "LBNFLogger.hh"
#include "LBNFParameterRegistry.hh"

#include <ctime>
#include <iomanip>

LBNFLogger& LBNFLogger::Instance()
{
  auto& PR=LBNFParameterRegistry::Instance();
  PR.Register<G4String>("Config","LogLevel","","DEBUG"); //assume lowest level otherwise no debug messages until parameter is set in macro
    static LBNFLogger instance;
    return instance;
}

void LBNFLogger::SetMinLevel(LogLevel level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mode_     = Mode::kThreshold;
    minLevel_ = level;
}

void LBNFLogger::SetEnabledLevels(std::initializer_list<LogLevel> levels)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mode_           = Mode::kExplicit;
    enabledLevels_  = std::set<LogLevel>(levels);
}

void LBNFLogger::EnableLevel(LogLevel level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mode_ = Mode::kExplicit;
    enabledLevels_.insert(level);
}

void LBNFLogger::DisableLevel(LogLevel level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mode_ = Mode::kExplicit;
    enabledLevels_.erase(level);
}

bool LBNFLogger::IsEnabled(LogLevel level) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (mode_ == Mode::kThreshold) {
      auto& PR=LBNFParameterRegistry::Instance();
      G4String minL=PR.GetValue<G4String>("Config","LogLevel");
      
      return static_cast<int>(level) >= static_cast<int>(LevelEnum(minL));
    }
    return enabledLevels_.count(level) != 0;
}

void LBNFLogger::SetLogFile(const std::string& path, bool append)
{
    std::lock_guard<std::mutex> lock(mutex_);
    fileStream_.open(path, append ? std::ios::app : std::ios::trunc);
}

void LBNFLogger::UseColor(bool enable)
{
    std::lock_guard<std::mutex> lock(mutex_);
    useColor_ = enable;
}

void LBNFLogger::ShowTimestamp(bool enable)
{
    std::lock_guard<std::mutex> lock(mutex_);
    showTimestamp_ = enable;
}

const char* LBNFLogger::LevelName(LogLevel level)
{
    switch (level)
    {
        case LogLevel::kDebug:
            return "DEBUG";
        case LogLevel::kInfo:
            return "INFO";
        case LogLevel::kWarn:
            return "WARN";
        case LogLevel::kError:
            return "ERROR";
    }
    return "UNKNOWN";
}

LogLevel LBNFLogger::LevelEnum(std::string str) {
  static const std::map<std::string, LogLevel> enumMap = {
    {"DEBUG", LogLevel::kDebug},
    {"INFO",  LogLevel::kInfo},
    {"WARN",  LogLevel::kWarn},
    {"ERROR", LogLevel::kError}
  };
  LogLevel level = LogLevel::kDebug; //fail to DEBUG if level mistyped
  auto it = enumMap.find(str);
  if (it!=enumMap.end())
    return it->second;

  return level;
}

namespace
{
const char* ColorFor(LogLevel level)
{
    switch (level)
    {
        case LogLevel::kDebug:
            return "\033[36m";  // cyan
        case LogLevel::kInfo:
            return "\033[32m";  // green
        case LogLevel::kWarn:
            return "\033[33m";  // yellow
        case LogLevel::kError:
            return "\033[31m";  // red
    }
    return "";
}
constexpr const char* kColorReset = "\033[0m";
}  // namespace

void LBNFLogger::Log(LogLevel level, const std::string& message, const char* file, int line)
{
    if (!IsEnabled(level))
        return;
    Write(level, message, file, line);
}

void LBNFLogger::LogRaw(LogLevel level, const std::string& text)
{
    if (!IsEnabled(level))
        return;

    std::string trimmed = text;
    while (!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r'))
        trimmed.pop_back();
    if (trimmed.empty())
        return;

    Write(level, trimmed, nullptr, 0);
}

void LBNFLogger::Write(LogLevel level, const std::string& message, const char* file, int line)
{
    std::lock_guard<std::mutex> lock(mutex_);

    std::ostringstream out;

    if (showTimestamp_)
    {
        std::time_t now = std::time(nullptr);
        std::tm tmBuf{};
#if defined(_WIN32)
        localtime_s(&tmBuf, &now);
#else
        localtime_r(&now, &tmBuf);
#endif
        out << std::put_time(&tmBuf, "%H:%M:%S") << ' ';
    }

    out << '[' << LevelName(level) << ']';
    if (file != nullptr)
        out << ' ' << file << ':' << line;
    out << ' ' << message;

    const std::string line_str = out.str();

    // Write straight to the real stdio streams (bypassing std::cout/cerr),
    // so this works correctly even while std::cout/std::cerr are redirected
    // into this very logger (see StdRedirector).
    std::FILE* dest = (level == LogLevel::kError || level == LogLevel::kWarn) ? stderr : stdout;

    if (useColor_)
        std::fprintf(dest, "%s%s%s\n", ColorFor(level), line_str.c_str(), kColorReset);
    else
        std::fprintf(dest, "%s\n", line_str.c_str());
    std::fflush(dest);

    if (fileStream_.is_open())
    {
        fileStream_ << line_str << '\n';
        fileStream_.flush();
    }
}
