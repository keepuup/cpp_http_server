#ifndef USER_DAO_H
#define USER_DAO_H

#include <string>

using namespace std;

// 查询用户密码哈希的结果
enum class QueryUserResult {
    SUCCESS,
    USER_NOT_FOUND,
    DATABASE_ERROR
};

// 插入用户的结果
enum class InsertUserResult {
    SUCCESS,
    DUPLICATE_USERNAME,
    DATABASE_ERROR
};

class UserDao {

public:

    // 根据用户名查询密码哈希
    QueryUserResult getPasswordHash(
        const string& username,
        string& password_hash
    );

    // 插入新用户
    InsertUserResult createUser(
        const string& username,
        const string& password_hash
    );
};

#endif
