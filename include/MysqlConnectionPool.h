
#ifndef MYSQL_CONNECTION_POOL_H
#define MYSQL_CONNECTION_POOL_H

#include <mysql/mysql.h>

#include <queue>
#include <mutex>
#include <condition_variable>
#include <string>
#include <cstddef>

using namespace std;

class MysqlConnectionPool {

private:
    queue<MYSQL*> connections;
    mutex mtx;
    condition_variable cv;

    bool initialized;
    bool shutdown;
    size_t max_size;
    size_t current_size;
    
    // 保存数据库连接配置，供断线重连使用
    string host;
    string user;
    string password;
    string database;
    unsigned int port;

    // 创建一个新的 MySQL 连接
    MYSQL* createConnection();

public:
    // 构造函数
    MysqlConnectionPool();

    // 析构函数
    ~MysqlConnectionPool();

    // 获取单例对象
    static MysqlConnectionPool& getInstance();

    // 初始化连接池
    bool init(
        const string& host,
        const string& user,
        const string& password,
        const string& database,
        unsigned int port,
        size_t pool_size
    );

    // 获取一个数据库连接
    MYSQL* getConnection();

    // 归还数据库连接
    void releaseConnection(MYSQL* conn);

    // 禁止复制连接池对象
    MysqlConnectionPool(const MysqlConnectionPool&) = delete;
    MysqlConnectionPool& operator=(const MysqlConnectionPool&) = delete;
};

#endif
