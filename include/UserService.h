
#ifndef USER_SERVICE_H
#define USER_SERVICE_H

#include <string>

using namespace std;

// 登录结果
enum class LoginResult {
    SUCCESS,
    USER_NOT_FOUND,
    WRONG_PASSWORD,
    DATABASE_ERROR
};

// 注册结果
enum class RegisterResult {
    SUCCESS,
    DUPLICATE_USERNAME,
    DATABASE_ERROR
};

class UserService {

public:

    // 登录：验证用户名和密码
    LoginResult verifyLogin(
        const string& username,
        const string& password
    );

    // 注册：生成密码哈希并创建用户
    RegisterResult registerUser(
        const string& username,
        const string& password
    );
};

#endif
