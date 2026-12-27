#include "Router.h"
#include "UserService.h"

#include <nlohmann/json.hpp>
#include <string>

using namespace std;
using json = nlohmann::json;


// ==================== JSON 响应辅助函数 ====================

string makeJsonResponse(
    int code,
    const string& message,
    const json& data = json::object()
) {
    json response;

    response["code"] = code;
    response["message"] = message;
    response["data"] = data;

    return response.dump();
}


// ==================== HTTP 路由处理 ====================

void handleRoute(
    const string& method,
    const string& path,
    const string& request_body,
    string& response_body,
    string& status
) {
    // 1. GET 请求
    if (method == "GET") {

        if (path == "/") {
            status = "200 OK";
            response_body =
                makeJsonResponse(0, "Hello from C++ HTTP Server");
        }
        else if (path == "/hello") {
            status = "200 OK";
            response_body =
                makeJsonResponse(0, "Hello World");
        }
        else {
            status = "404 Not Found";
            response_body =
                makeJsonResponse(404, "Not Found");
        }
    }

    // 2. POST 请求
    else if (method == "POST") {

        if (path == "/login") {
            try {
                json data = json::parse(request_body);

                string username =
                    data.at("username").get<string>();

                string password =
                    data.at("password").get<string>();

                if (username.empty() || password.empty()) {
                    response_body = makeJsonResponse(
                        400, "Username and password are required"
                    );
                    status = "400 Bad Request";
                }
                else {
                    UserService userService;

                    LoginResult result =
                        userService.verifyLogin(username, password);

                    if (result == LoginResult::SUCCESS) {
                        json user_data;
                        user_data["username"] = username;

                        response_body = makeJsonResponse(
                            0, "Login Successful", user_data
                        );

                        status = "200 OK";
                    }
                    else if (result == LoginResult::DATABASE_ERROR) {
                        response_body = makeJsonResponse(
                            500, "Internal Server Error"
                        );
                        status = "500 Internal Server Error";
                    }
                    else {
                        response_body = makeJsonResponse(
                            401, "Login Failed"
                        );
                        status = "401 Unauthorized";
                    }
                }
            }
            catch (const json::exception& e) {
                response_body = makeJsonResponse(
                    400, "Invalid JSON or missing fields"
                );
                status = "400 Bad Request";
            }
        }

        else if (path == "/register") {
            try {
                json data = json::parse(request_body);

                if (!data.contains("username") ||
                    !data.contains("password") ||
                    !data["username"].is_string() ||
                    !data["password"].is_string()) {

                    response_body = makeJsonResponse(
                        400, "Invalid request data"
                    );
                    status = "400 Bad Request";
                }
                else {
                    string username =
                        data["username"].get<string>();

                    string password =
                        data["password"].get<string>();

                    if (username.empty() || password.empty()) {
                        response_body = makeJsonResponse(
                            400, "Username and password are required"
                        );
                        status = "400 Bad Request";
                    }
                    else if (username.length() > 50 ||
                             password.length() > 72) {
                        response_body = makeJsonResponse(
                            400, "Username or password is too long"
                        );
                        status = "400 Bad Request";
                    }
                    else {
                        UserService userService;

                        RegisterResult result =
                            userService.registerUser(username, password);

                        if (result == RegisterResult::SUCCESS) {
                            json user_data;
                            user_data["username"] = username;

                            response_body = makeJsonResponse(
                                0, "Registration Successful", user_data
                            );

                            status = "201 Created";
                        }
                        else if (
                            result == RegisterResult::DUPLICATE_USERNAME
                        ) {
                            response_body = makeJsonResponse(
                                409, "Username already exists"
                            );
                            status = "409 Conflict";
                        }
                        else {
                            response_body = makeJsonResponse(
                                500, "Internal Server Error"
                            );
                            status = "500 Internal Server Error";
                        }
                    }
                }
            }
            catch (const json::exception& e) {
                response_body = makeJsonResponse(
                    400, "Invalid JSON"
                );
                status = "400 Bad Request";
            }
        }

        else {
            response_body = makeJsonResponse(404, "Not Found");
            status = "404 Not Found";
        }
    }

    // 3. 不支持的请求方法
    else {
        status = "405 Method Not Allowed";

        response_body = makeJsonResponse(
            405, "Method Not Allowed"
        );
    }
}
