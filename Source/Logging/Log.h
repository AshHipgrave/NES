#pragma once

#include <cstdlib>
#include <cstdint>
#include <memory>
#include <bitset>
#include <spdlog/logger.h>

#include "Core/Core.h"
#include "Logging/TraceBuffer.h"

using LogPtr = std::shared_ptr<spdlog::logger>;

enum class ELogLevel : uint8_t
{
    Off,
    Trace,
    Debug,
    Info,
    Warning,
    Error
};

class Log
{
public:
    Log(Log const&) = delete;
    void operator=(Log const&) = delete;

    static Log& GetInstance()
    {
        static Log instance;

        return instance;
    }

    LogPtr GetLogger() const;

    ELogLevel GetLogLevel() const;
    void SetLogLevel(const ELogLevel InNewLevel);

private:
    Log();

    void Init();

private:
    LogPtr m_Logger = nullptr;

    spdlog::level::level_enum ToSpdLogEnum(const ELogLevel InLogLevel) const;

    ELogLevel FromSpdLogEnum(const spdlog::level::level_enum InLogLevel) const;
};

#if EMULATOR_DEBUG_BUILD
    #define EMULATOR_LOG_TRACE(...) Log::GetInstance().GetLogger()->trace(__VA_ARGS__)
    #define EMULATOR_LOG_DEBUG(...) Log::GetInstance().GetLogger()->debug(__VA_ARGS__)
#else
    #define EMULATOR_LOG_TRACE(...) (void(0))
    #define EMULATOR_LOG_DEBUG(...) (void(0))
#endif

#define EMULATOR_LOG_INFO(...)  Log::GetInstance().GetLogger()->info(__VA_ARGS__)
#define EMULATOR_LOG_WARN(...)  Log::GetInstance().GetLogger()->warn(__VA_ARGS__)
#define EMULATOR_LOG_ERROR(...) Log::GetInstance().GetLogger()->error(__VA_ARGS__)

#define EMULATOR_LOG_FATAL(...)                                \
    do                                                         \
    {                                                          \
        Log::GetInstance().GetLogger()->critical(__VA_ARGS__); \
        EMULATOR_WRITE_TRACE();                                \
        EMULATOR_DEBUG_BREAK();                                \
        std::exit(EXIT_FAILURE);                               \
    }                                                          \
    while (0)

#define EMULATOR_LOG_WARN_ONCE(InAddress, ...)                 \
    do                                                         \
    {                                                          \
        static std::bitset<0x10000> loggedAddresses;           \
                                                               \
        if (loggedAddresses.test(InAddress) == false)          \
        {                                                      \
            loggedAddresses.set(InAddress);                    \
            EMULATOR_LOG_WARN(__VA_ARGS__);                    \
        }                                                      \
    } while (0)