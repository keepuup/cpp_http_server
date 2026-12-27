#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>

using namespace std;

enum class LogLevel
{
    INFO,
    WARNING,
    ERROR
};

class Logger
{
private:
    ofstream log_file;
    mutex mtx;

    Logger();

    // 获取日志级别名称
    string getLevelName(LogLevel level);

public:
    ~Logger();

    // 获取单例对象
    static Logger& getInstance();

    // 初始化日志文件
    bool init(const string& filename);

    // 写入日志
    void log(LogLevel level, const string& message);

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
};

#endif
