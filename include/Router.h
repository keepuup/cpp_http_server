#ifndef ROUTER_H
#define ROUTER_H

#include <string>

using namespace std;

// 根据 HTTP 请求方法、路径和请求体，生成响应内容和状态码
void handleRoute(
    const string& method,
    const string& path,
    const string& request_body,
    string& response_body,
    string& status
);

#endif
