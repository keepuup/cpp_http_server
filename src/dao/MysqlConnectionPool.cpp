
#include "MysqlConnectionPool.h"
#include "Logger.h"

#include <vector>
#include <cstddef>
#include <chrono>

// 构造函数
MysqlConnectionPool::MysqlConnectionPool()
    : initialized(false),
      shutdown(false),
      max_size(0),
      current_size(0)
{
}

// 析构函数：关闭连接池中的空闲连接
MysqlConnectionPool::~MysqlConnectionPool()
{
    {
        lock_guard<mutex> lock(mtx);

        shutdown = true;

        while (!connections.empty())
        {
            MYSQL* conn = connections.front();
            connections.pop();

            mysql_close(conn);
        }

        current_size = 0;
    }

    cv.notify_all();

    Logger::getInstance().log(
        LogLevel::INFO,
        "MySQL connection pool has been shut down."
    );
}

// 获取单例对象
MysqlConnectionPool& MysqlConnectionPool::getInstance()
{
    static MysqlConnectionPool instance;
    return instance;
}

// 创建一个新的 MySQL 连接
MYSQL* MysqlConnectionPool::createConnection()
{
    Logger& logger = Logger::getInstance();

    MYSQL* conn = mysql_init(nullptr);

    if (conn == nullptr)
    {
        logger.log(
            LogLevel::ERROR,
            "mysql_init failed."
        );

        return nullptr;
    }

    // 设置连接超时：5秒
    unsigned int connect_timeout = 5;

    if (mysql_options(
        conn,
        MYSQL_OPT_CONNECT_TIMEOUT,
        &connect_timeout
    ) != 0)
    {
        logger.log(
            LogLevel::ERROR,
            string("Failed to set MySQL connect timeout: ") +
            mysql_error(conn)
        );

        mysql_close(conn);
        return nullptr;
    }

    // 设置读超时：10秒
    unsigned int read_timeout = 10;

    if (mysql_options(
        conn,
        MYSQL_OPT_READ_TIMEOUT,
        &read_timeout
    ) != 0)
    {
        logger.log(
            LogLevel::ERROR,
            string("Failed to set MySQL read timeout: ") +
            mysql_error(conn)
        );

        mysql_close(conn);
        return nullptr;
    }

    // 设置写超时：10秒
    unsigned int write_timeout = 10;

    if (mysql_options(
        conn,
        MYSQL_OPT_WRITE_TIMEOUT,
        &write_timeout
    ) != 0)
    {
        logger.log(
            LogLevel::ERROR,
            string("Failed to set MySQL write timeout: ") +
            mysql_error(conn)
        );

        mysql_close(conn);
        return nullptr;
    }

    // 建立数据库连接
    if (mysql_real_connect(
        conn,
        host.c_str(),
        user.c_str(),
        password.c_str(),
        database.c_str(),
        port,
        nullptr,
        0
    ) == nullptr)
    {
        logger.log(
            LogLevel::ERROR,
            string("MySQL connection failed: ") +
            mysql_error(conn)
        );

        mysql_close(conn);
        return nullptr;
    }

    return conn;
}

// 初始化连接池
bool MysqlConnectionPool::init(
    const string& host,
    const string& user,
    const string& password,
    const string& database,
    unsigned int port,
    size_t pool_size)
{
    Logger& logger = Logger::getInstance();

    if (pool_size == 0)
    {
        logger.log(
            LogLevel::ERROR,
            "MySQL connection pool size cannot be zero."
        );

        return false;
    }

    // 整个初始化过程加锁
    lock_guard<mutex> lock(mtx);

    if (shutdown || initialized)
    {
        logger.log(
            LogLevel::WARNING,
            "MySQL connection pool initialization rejected."
        );

        return false;
    }

    // 保存数据库配置
    this->host = host;
    this->user = user;
    this->password = password;
    this->database = database;
    this->port = port;

    vector<MYSQL*> temp_connections;

    for (size_t i = 0; i < pool_size; ++i)
    {
        MYSQL* conn = createConnection();

        if (conn == nullptr)
        {
            // 创建失败，关闭已经创建的连接
            for (MYSQL* item : temp_connections)
            {
                mysql_close(item);
            }

            logger.log(
                LogLevel::ERROR,
                "MySQL connection pool initialization failed."
            );

            return false;
        }

        temp_connections.push_back(conn);
    }

    // 所有连接创建成功后，正式初始化连接池
    for (MYSQL* conn : temp_connections)
    {
        connections.push(conn);
    }

    max_size = pool_size;
    current_size = temp_connections.size();
    initialized = true;

    logger.log(
        LogLevel::INFO,
        "MySQL connection pool initialized, size = " +
        to_string(pool_size)
    );

    return true;
}

// 获取数据库连接
MYSQL* MysqlConnectionPool::getConnection()
{
    Logger& logger = Logger::getInstance();

    MYSQL* conn = nullptr;

    {
        unique_lock<mutex> lock(mtx);

        if (!initialized || shutdown)
        {
            logger.log(
                LogLevel::ERROR,
                "Cannot get MySQL connection: pool is not initialized or shutting down."
            );

            return nullptr;
        }

        // 最多等待5秒
        bool available = cv.wait_for(
            lock,
            chrono::seconds(5),
            [this]()
            {
                return shutdown ||
                       !connections.empty() ||
                       current_size < max_size;
            }
        );

        if (!available)
        {
            logger.log(
                LogLevel::WARNING,
                "Waiting for MySQL connection timed out."
            );

            return nullptr;
        }

        if (shutdown)
        {
            return nullptr;
        }

        // 优先使用已有的空闲连接
        if (!connections.empty())
        {
            conn = connections.front();
            connections.pop();
        }
        else
        {
            // 没有空闲连接，尝试创建新连接
            ++current_size;

            lock.unlock();

            conn = createConnection();

            if (conn == nullptr)
            {
                {
                    lock_guard<mutex> guard(mtx);
                    --current_size;
                }

                cv.notify_all();

                logger.log(
                    LogLevel::ERROR,
                    "Failed to create MySQL connection when requested."
                );

                return nullptr;
            }

            return conn;
        }
    }

    // 检查取出的连接是否正常
    if (mysql_ping(conn) != 0)
    {
        logger.log(
            LogLevel::WARNING,
            "MySQL connection health check failed. Reconnecting."
        );

        mysql_close(conn);

        conn = createConnection();

        if (conn == nullptr)
        {
            {
                lock_guard<mutex> lock(mtx);
                --current_size;
            }

            cv.notify_all();

            logger.log(
                LogLevel::ERROR,
                "Failed to reconnect MySQL connection."
            );

            return nullptr;
        }

        logger.log(
            LogLevel::INFO,
            "MySQL connection reconnected successfully."
        );
    }

    return conn;
}

// 将使用完的连接归还到连接池
void MysqlConnectionPool::releaseConnection(MYSQL* conn)
{
    if (conn == nullptr)
    {
        return;
    }

    Logger& logger = Logger::getInstance();

    bool need_create = false;
    bool return_failed = false;

    {
        lock_guard<mutex> lock(mtx);

        if (shutdown)
        {
            mysql_close(conn);
            return;
        }

        // 尝试将连接归还到空闲队列
        try
        {
            connections.push(conn);
        }
        catch (...)
        {
            --current_size;
            mysql_close(conn);
            return_failed = true;
        }

        // 只有成功归还连接，才尝试补充
        if (!return_failed && current_size < max_size)
        {
            ++current_size;
            need_create = true;
        }
    }

    cv.notify_all();

    if (return_failed)
    {
        logger.log(
            LogLevel::ERROR,
            "Failed to return MySQL connection to pool."
        );

        return;
    }

    // 在锁外创建新连接
    if (need_create)
    {
        MYSQL* new_conn = createConnection();

        bool close_new_conn = false;

        {
            lock_guard<mutex> lock(mtx);

            if (new_conn == nullptr || shutdown)
            {
                --current_size;
                close_new_conn = (new_conn != nullptr);
            }
            else
            {
                try
                {
                    connections.push(new_conn);
                }
                catch (...)
                {
                    --current_size;
                    close_new_conn = true;
                }
            }
        }

        if (close_new_conn)
        {
            mysql_close(new_conn);
        }

        if (new_conn == nullptr)
        {
            logger.log(
                LogLevel::ERROR,
                "Automatic MySQL connection replenishment failed."
            );
        }
        else if (close_new_conn)
        {
            logger.log(
                LogLevel::ERROR,
                "Failed to add replenished MySQL connection to pool."
            );
        }
        else
        {
            logger.log(
                LogLevel::INFO,
                "MySQL connection pool replenished successfully."
            );
        }

        cv.notify_all();
    }
}

