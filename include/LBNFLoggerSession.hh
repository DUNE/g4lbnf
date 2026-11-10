#ifndef LBNFLOGGERSESSION_HH
#define LBNFLOGGERSESSION_HH 1

#include "LBNFLogger.hh"

#include "G4String.hh"
#include "G4UIsession.hh"

// Routes G4cout/G4cerr output into the Logger.
class LBNFLoggerSession : public G4UIsession
{
  public:
    G4int ReceiveG4cout(const G4String& msg) override
    {
        LBNFLogger::Instance().LogRaw(LogLevel::kInfo, msg);
        return 0;
    }

    G4int ReceiveG4cerr(const G4String& msg) override
    {
        LBNFLogger::Instance().LogRaw(LogLevel::kError, msg);
        return 0;
    }
};

// Redirects a std::ostream (typically std::cout or std::cerr) into the
// LBNFLogger. Characters are buffered until a newline is seen; each completed
// line is forwarded to LBNFLogger::LogRaw() at the given fixed level.
class StdRedirector : public std::streambuf
{
  public:
    StdRedirector(std::ostream& stream, LogLevel level)
        : stream_(stream), level_(level), original_(stream.rdbuf(this))
    {
    }

    ~StdRedirector() override { stream_.rdbuf(original_); }

    StdRedirector(const StdRedirector&)            = delete;
    StdRedirector& operator=(const StdRedirector&) = delete;

  protected:
    int overflow(int c) override
    {
        if (c != EOF)
        {
            if (c == '\n')
                Flush();
            else
                buffer_.push_back(static_cast<char>(c));
        }
        return c;
    }

    std::streamsize xsputn(const char* s, std::streamsize n) override
    {
        for (std::streamsize i = 0; i < n; ++i)
        {
            if (s[i] == '\n')
                Flush();
            else
                buffer_.push_back(s[i]);
        }
        return n;
    }

    int sync() override
    {
        // Deliberately does NOT flush partial (no-newline-yet) content: a
        // stray std::flush shouldn't split one logical line into two log
        // entries. Anything still buffered is emitted once a newline
        // arrives, or when this object is destroyed.
        return 0;
    }

  private:
    void Flush()
    {
        if (!buffer_.empty())
        {
            LBNFLogger::Instance().LogRaw(level_, buffer_);
            buffer_.clear();
        }
    }

    std::ostream& stream_;
    LogLevel level_;
    std::streambuf* original_;
    std::string buffer_;
};

#endif
