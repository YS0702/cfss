#pragma once

#include <iostream>
#include <fstream>
#include <mutex>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

enum class LogLevel
{
    FATAL = 0,
    INFO = 1,
    WARNING = 2,
    DEBUG = 3
};

class Logger
{
private:
    static inline std::mutex mtx_;
    static inline std::ofstream ofs_;
    static inline LogLevel level_ = LogLevel::DEBUG;

    static std::string level_name(LogLevel lv)
    {
        switch (lv)
        {
            case LogLevel::FATAL:   return "FATAL";
            case LogLevel::INFO:    return "INFO";
            case LogLevel::WARNING: return "WARNING";
            case LogLevel::DEBUG:   return "DEBUG";
        }
        return "UNKNOWN";
    }

public:
    static void init(const std::string &logfile)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        ofs_.open(logfile, std::ios::app);

        if (!ofs_)
        {
            std::cerr << "Logger: cannot open " << logfile << std::endl;
        }
    }

    static void set_level(LogLevel lv)
    {
        std::lock_guard<std::mutex> lk(mtx_);
        level_ = lv;
    }

    static void log(LogLevel lv, const std::string &msg)
    {
        if (lv > level_) { return; }

        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);

        std::tm tm{};
        #if defined(_WIN32)
            localtime_s(&tm, &t);
        #else
            localtime_r(&t, &tm);
        #endif

        std::ostringstream ts;
        ts << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");

        std::lock_guard<std::mutex> lk(mtx_);
        std::string line = "[" + ts.str() + "][" + level_name(lv) + "] " + msg + "\n";
        std::cerr << line;
        if (ofs_) { ofs_ << line << std::flush; }
    }
};
