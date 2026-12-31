
/** $VER: Log.cpp (2026.12.23) P. Stuer - Another logger implementation **/

#include "pch.h"

#include "Log.h"

#pragma hdrstop

class null_log_t : public ilog_t
{
public:
    null_log_t() = default;

    null_log_t(const null_log_t &) = delete;
    null_log_t(null_log_t &&) = delete;

    null_log_t & operator=(const null_log_t &) = delete;
    null_log_t & operator=(null_log_t &&) = delete;

    virtual ~null_log_t() final = default;

    ilog_t & SetLevel(LogLevel level) noexcept override final { return *this; }
    LogLevel GetLevel() const noexcept override final { return LogLevel::Never; }

    ilog_t & AtFatal() noexcept override final { return *this; }
    ilog_t & AtError() noexcept override final { return *this; }
    ilog_t & AtWarn() noexcept override final { return *this; }
    ilog_t & AtInfo() noexcept override final { return *this; }
    ilog_t & AtDebug() noexcept override final { return *this; }
    ilog_t & AtTrace() noexcept override final { return *this; }

    ilog_t & Write(const char * format, ... ) noexcept override final { return *this; }
    ilog_t & Write(const char * format, va_list args) noexcept override final { return *this; }
};

static null_log_t _Null;
ilog_t & Null = _Null;

class log_impl_t : public ilog_t
{
public:
#if defined(_DEBUG)
    log_impl_t() noexcept { SetLevel(LogLevel::Debug); }
#else
    log_impl_t() noexcept { SetLevel(LogLevel::Info); }
#endif

    log_impl_t(const log_impl_t &) = delete;
    log_impl_t(log_impl_t &&) = delete;

    log_impl_t & operator=(const log_impl_t &) = delete;
    log_impl_t & operator=(log_impl_t &&) = delete;

    virtual ~log_impl_t() final = default;

    ilog_t & SetLevel(LogLevel level) noexcept override final
    {
        if ((level < LogLevel::Never) || (level > LogLevel::Always))
            level = LogLevel::Info;

        _Level.store(level, std::memory_order_relaxed);

        return *this;
    }

    LogLevel GetLevel() const noexcept override final
    {
        return _Level.load(std::memory_order_relaxed);
    }

    ilog_t & AtFatal() noexcept override final
    {
        return (_Level.load(std::memory_order_relaxed) >= LogLevel::Fatal) ? *this : Null;
    }

    ilog_t & AtError() noexcept override final
    {
        return (_Level.load(std::memory_order_relaxed) >= LogLevel::Error) ? *this : Null;
    }

    ilog_t & AtWarn() noexcept override final
    {
        return (_Level.load(std::memory_order_relaxed) >= LogLevel::Warn) ? *this : Null;
    }

    ilog_t & AtInfo() noexcept override final
    {
        return (_Level.load(std::memory_order_relaxed) >= LogLevel::Info) ? *this : Null;
    }

    ilog_t & AtDebug() noexcept override final
    {
        return (_Level.load(std::memory_order_relaxed) >= LogLevel::Debug) ? *this : Null;
    }

    ilog_t & AtTrace() noexcept override final
    {
        return (_Level.load(std::memory_order_relaxed) >= LogLevel::Trace) ? *this : Null;
    }

    ilog_t & Write(const char * format, ... ) noexcept override final
    {
        va_list args;

        va_start(args, format);

        Write(format, args);

        va_end(args);

        return *this;
    }

    ilog_t & Write(const char * format, va_list args) noexcept override final
    {
        char Line[1024] = { };

        (void) ::vsnprintf(Line, sizeof(Line) - 1, format, args);
        console::print(Line);

        return *this;
    }

private:
    std::atomic<LogLevel> _Level;
};

static log_impl_t _LogImpl;
ilog_t & Log = _LogImpl;
