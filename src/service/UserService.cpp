
#include "UserService.h"
#include "UserDao.h"
#include "Logger.h"

#include <crypt.h>
#include <cstring>

// 登录业务逻辑
LoginResult UserService::verifyLogin(
    const string& username,
    const string& password
) {
    UserDao userDao;

    string stored_hash;

    QueryUserResult query_result =
        userDao.getPasswordHash(username, stored_hash);

    if (query_result == QueryUserResult::USER_NOT_FOUND) {
        Logger::getInstance().log(
            LogLevel::WARNING,
            "Login failed: user not found, username = " + username
        );

        return LoginResult::USER_NOT_FOUND;
    }

    if (query_result == QueryUserResult::DATABASE_ERROR) {
        Logger::getInstance().log(
            LogLevel::ERROR,
            "Login failed: database query error."
        );

        return LoginResult::DATABASE_ERROR;
    }

    // 使用 bcrypt 验证密码
    struct crypt_data data;
    memset(&data, 0, sizeof(data));

    char* calculated_hash =
        crypt_r(password.c_str(), stored_hash.c_str(), &data);

    if (calculated_hash == nullptr) {
        Logger::getInstance().log(
            LogLevel::ERROR,
            "Login failed: bcrypt verification error."
        );

        return LoginResult::DATABASE_ERROR;
    }

    if (strcmp(calculated_hash, stored_hash.c_str()) == 0) {
        Logger::getInstance().log(
            LogLevel::INFO,
            "User login successful, username = " + username
        );

        return LoginResult::SUCCESS;
    }

    Logger::getInstance().log(
        LogLevel::WARNING,
        "Login failed: wrong password, username = " + username
    );

    return LoginResult::WRONG_PASSWORD;
}


// 注册业务逻辑
RegisterResult UserService::registerUser(
    const string& username,
    const string& password
) {
    // 1. 生成 bcrypt 盐值
    char setting[CRYPT_GENSALT_OUTPUT_SIZE];

    if (crypt_gensalt_rn(
        "$2b$",
        12,
        nullptr,
        0,
        setting,
        sizeof(setting)
    ) == nullptr) {
        Logger::getInstance().log(
            LogLevel::ERROR,
            "Registration failed: bcrypt salt generation error."
        );

        return RegisterResult::DATABASE_ERROR;
    }

    // 2. 使用 bcrypt 生成密码哈希
    struct crypt_data data;
    memset(&data, 0, sizeof(data));

    char* generated_hash =
        crypt_r(password.c_str(), setting, &data);

    if (generated_hash == nullptr) {
        Logger::getInstance().log(
            LogLevel::ERROR,
            "Registration failed: bcrypt hash generation error."
        );

        return RegisterResult::DATABASE_ERROR;
    }

    // 3. 保存密码哈希
    string password_hash = generated_hash;

    // 4. 调用 DAO 插入数据库
    UserDao userDao;

    InsertUserResult insert_result =
        userDao.createUser(username, password_hash);

    // 5. 转换 DAO 结果为业务结果
    if (insert_result == InsertUserResult::SUCCESS) {
        Logger::getInstance().log(
            LogLevel::INFO,
            "User registration successful, username = " + username
        );

        return RegisterResult::SUCCESS;
    }

    if (insert_result == InsertUserResult::DUPLICATE_USERNAME) {
        Logger::getInstance().log(
            LogLevel::WARNING,
            "Registration failed: duplicate username = " + username
        );

        return RegisterResult::DUPLICATE_USERNAME;
    }

    Logger::getInstance().log(
        LogLevel::ERROR,
        "Registration failed: database error, username = " + username
    );

    return RegisterResult::DATABASE_ERROR;
}

