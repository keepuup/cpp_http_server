
#include "UserDao.h"
#include "MysqlConnectionPool.h"
#include "Logger.h"

#include <mysql/mysql.h>
#include <cstring>

// RAII：函数结束时自动归还数据库连接
class ConnectionGuard {
private:
    MysqlConnectionPool& pool;
    MYSQL* conn;

public:
    ConnectionGuard(MysqlConnectionPool& p, MYSQL* c)
        : pool(p), conn(c)
    {
    }

    ~ConnectionGuard()
    {
        if (conn != nullptr) {
            pool.releaseConnection(conn);
        }
    }

    ConnectionGuard(const ConnectionGuard&) = delete;
    ConnectionGuard& operator=(const ConnectionGuard&) = delete;

    ConnectionGuard(ConnectionGuard&&) = delete;
    ConnectionGuard& operator=(ConnectionGuard&&) = delete;
};


// 查询用户密码哈希
QueryUserResult UserDao::getPasswordHash(
    const string& username,
    string& password_hash
) {
    Logger& logger = Logger::getInstance();

    MysqlConnectionPool& pool = MysqlConnectionPool::getInstance();

    MYSQL* conn = pool.getConnection();

    if (conn == nullptr) {
        logger.log(
            LogLevel::ERROR,
            "Database connection acquisition failed."
        );

        return QueryUserResult::DATABASE_ERROR;
    }

    ConnectionGuard guard(pool, conn);

    MYSQL_STMT* stmt = mysql_stmt_init(conn);

    if (stmt == nullptr) {
        logger.log(
            LogLevel::ERROR,
            "Failed to initialize MySQL statement."
        );

        return QueryUserResult::DATABASE_ERROR;
    }

    const char* sql =
        "SELECT password_hash FROM users WHERE username = ?";

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL prepare failed: ") + mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return QueryUserResult::DATABASE_ERROR;
    }

    MYSQL_BIND param[1]{};

    param[0].buffer_type = MYSQL_TYPE_STRING;
    param[0].buffer = const_cast<char*>(username.c_str());
    param[0].buffer_length = username.length();

    if (mysql_stmt_bind_param(stmt, param) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL parameter binding failed: ") +
            mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return QueryUserResult::DATABASE_ERROR;
    }

    if (mysql_stmt_execute(stmt) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL query execution failed: ") +
            mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return QueryUserResult::DATABASE_ERROR;
    }

    char hash_buffer[256]{};
    unsigned long hash_length = 0;
    bool is_null = false;
    bool is_truncated = false;

    MYSQL_BIND result[1]{};

    result[0].buffer_type = MYSQL_TYPE_STRING;
    result[0].buffer = hash_buffer;
    result[0].buffer_length = sizeof(hash_buffer);
    result[0].length = &hash_length;
    result[0].is_null = &is_null;
    result[0].error = &is_truncated;

    if (mysql_stmt_bind_result(stmt, result) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL result binding failed: ") +
            mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return QueryUserResult::DATABASE_ERROR;
    }

    if (mysql_stmt_store_result(stmt) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL result storage failed: ") +
            mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return QueryUserResult::DATABASE_ERROR;
    }

    int fetch_result = mysql_stmt_fetch(stmt);

    QueryUserResult final_result;

    if (fetch_result == MYSQL_NO_DATA) {
        final_result = QueryUserResult::USER_NOT_FOUND;
    }
    else if (fetch_result != 0 || is_null ||
             is_truncated || hash_length >= sizeof(hash_buffer)) {

        logger.log(
            LogLevel::ERROR,
            "Failed to fetch user password hash from database."
        );

        final_result = QueryUserResult::DATABASE_ERROR;
    }
    else {
        password_hash.assign(hash_buffer, hash_length);
        final_result = QueryUserResult::SUCCESS;
    }

    mysql_stmt_close(stmt);

    return final_result;
}


// 插入新用户
InsertUserResult UserDao::createUser(
    const string& username,
    const string& password_hash
) {
    Logger& logger = Logger::getInstance();

    MysqlConnectionPool& pool = MysqlConnectionPool::getInstance();

    MYSQL* conn = pool.getConnection();

    if (conn == nullptr) {
        logger.log(
            LogLevel::ERROR,
            "Database connection acquisition failed during registration."
        );

        return InsertUserResult::DATABASE_ERROR;
    }

    ConnectionGuard guard(pool, conn);

    MYSQL_STMT* stmt = mysql_stmt_init(conn);

    if (stmt == nullptr) {
        logger.log(
            LogLevel::ERROR,
            "Failed to initialize MySQL statement for registration."
        );

        return InsertUserResult::DATABASE_ERROR;
    }

    const char* sql =
        "INSERT INTO users (username, password_hash) VALUES (?, ?)";

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL prepare failed: ") + mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return InsertUserResult::DATABASE_ERROR;
    }

    MYSQL_BIND params[2]{};

    unsigned long username_length = username.length();
    unsigned long hash_length = password_hash.length();

    params[0].buffer_type = MYSQL_TYPE_STRING;
    params[0].buffer = const_cast<char*>(username.c_str());
    params[0].buffer_length = username_length;
    params[0].length = &username_length;

    params[1].buffer_type = MYSQL_TYPE_STRING;
    params[1].buffer = const_cast<char*>(password_hash.c_str());
    params[1].buffer_length = hash_length;
    params[1].length = &hash_length;

    if (mysql_stmt_bind_param(stmt, params) != 0) {
        logger.log(
            LogLevel::ERROR,
            string("SQL parameter binding failed: ") +
            mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return InsertUserResult::DATABASE_ERROR;
    }

    if (mysql_stmt_execute(stmt) != 0) {
        unsigned int error_code = mysql_stmt_errno(stmt);

        if (error_code == 1062) {
            logger.log(
                LogLevel::WARNING,
                "Database rejected registration: duplicate username."
            );

            mysql_stmt_close(stmt);
            return InsertUserResult::DUPLICATE_USERNAME;
        }

        logger.log(
            LogLevel::ERROR,
            string("SQL insert execution failed: ") +
            mysql_stmt_error(stmt)
        );

        mysql_stmt_close(stmt);
        return InsertUserResult::DATABASE_ERROR;
    }

    mysql_stmt_close(stmt);

    return InsertUserResult::SUCCESS;
}

