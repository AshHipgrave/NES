#include "pch.h"
#include "Logging/Log.h"

Log::Log()
{
    Init();
}

void Log::Init()
{
    auto consoleLogger = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    auto fileLogger = std::make_shared<spdlog::sinks::basic_file_sink_mt>("Emulator.log", true);

    m_Logger = std::make_shared<spdlog::logger>("Emulator", consoleLogger);

    try
    {
        m_Logger->sinks().push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>("Emulator.log", true));
    }
    catch (const spdlog::spdlog_ex& InException)
    {
        m_Logger->warn("Failed to create log file: {}", InException.what());
    }

    m_Logger->set_pattern("%v");
    m_Logger->flush_on(spdlog::level::err);

#if EMULATOR_DEBUG_BUILD
    m_Logger->set_level(spdlog::level::debug);
#else
    m_Logger->set_level(spdlog::level::warn);
#endif

}

spdlog::level::level_enum Log::ToSpdLogEnum(const ELogLevel InLogLevel) const
{
    switch (InLogLevel)
    {
        case ELogLevel::Off:     return spdlog::level::off;
        case ELogLevel::Trace:   return spdlog::level::trace;
        case ELogLevel::Debug:   return spdlog::level::debug;
        case ELogLevel::Info:    return spdlog::level::info;
        case ELogLevel::Warning: return spdlog::level::warn;
        case ELogLevel::Error:   return spdlog::level::err;
        case ELogLevel::Fatal:   return spdlog::level::critical;
    }

    return spdlog::level::off;
}

ELogLevel Log::FromSpdLogEnum(const spdlog::level::level_enum InLogLevel) const
{
    switch (InLogLevel)
    {
        case spdlog::level::off:      return ELogLevel::Off;
        case spdlog::level::trace:    return ELogLevel::Trace;
        case spdlog::level::debug:    return ELogLevel::Debug;
        case spdlog::level::info:     return ELogLevel::Info;
        case spdlog::level::warn:     return ELogLevel::Warning;
        case spdlog::level::err:      return ELogLevel::Error;
        case spdlog::level::critical: return ELogLevel::Fatal;
    }

    return ELogLevel::Off;
}

LogPtr Log::GetLogger() const
{
    return m_Logger;
}

ELogLevel Log::GetLogLevel() const
{
    return FromSpdLogEnum(m_Logger->level());
}

void Log::SetLogLevel(const ELogLevel InNewLevel)
{
    m_Logger->set_level(ToSpdLogEnum(InNewLevel));
}
