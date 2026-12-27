#include "Logger.h"

#include <iostream>
#include <ctime>
#include <iomanip>
#include <sstream>

using namespace std;

// 构造函数
Logger::Logger()
{
}

// 析构函数
Logger::~Logger()
{
    lock_guard<mutex> lock(mtx);

    if (log_file.is_open())
    {
        log_file.close();
    }
}

// 获取单例对象
Logger& Logger::getInstance()
{
    static Logger instance;
    return instance;
}

// 初始化日志文件
bool Logger::init(const string& filename)
{
    lock_guard<mutex> lock(mtx);

    if (log_file.is_open())
    {
        return true;
    }

    log_file.open(filename, ios::app);

    return log_file.is_open();
}

// 获取日志级别名称
string Logger::getLevelName(LogLevel level)
{
    switch (level)
    {
        case LogLevel::INFO:
            return "INFO";

        case LogLevel::WARNING:
            return "WARNING";

        case LogLevel::ERROR:
            return "ERROR";

        default:
            return "UNKNOWN";
    }
}

// 写入日志
void Logger::log(LogLevel level, const string& message)
{
    lock_guard<mutex> lock(mtx);

    // 获取当前时间
    time_t now = time(nullptr);

    struct tm time_info;
    localtime_r(&now, &time_info);

    // 格式化时间
    stringstream timestamp;

    timestamp << put_time(
        &time_info,
        "%Y-%m-%d %H:%M:%S"
    );

    // 生成日志内容
    string log_message =
        "[" + timestamp.str() + "] " +
        "[" + getLevelName(level) + "] " +
        message;

    // 输出到终端
    cout << log_message << endl;

    // 输出到文件
    if (log_file.is_open())
    {
        log_file << log_message << endl;
        log_file.flush();
    }
}
