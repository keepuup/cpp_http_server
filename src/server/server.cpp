#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>
#include <stdexcept>
#include <utility>
#include <sstream>
#include <map>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <csignal>
#include <chrono>
#include <cstdlib>

#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "Router.h"
#include "MysqlConnectionPool.h"
#include "Logger.h"

using namespace std;


// ==================== 服务器退出标志 ====================

// 服务器是否正在运行
volatile sig_atomic_t server_running = 1;


// ==================== SIGINT 信号处理函数 ====================

void handleSignal(int signum)
{
    if (signum == SIGINT)
    {
        server_running = 0;
    }
}


// ==================== 线程池 ====================

class ThreadPool {

private:

    vector<thread> workers;
    queue<function<void()>> tasks;

    mutex mtx;
    condition_variable cv;

    bool stop;

public:

    // 创建固定数量的工作线程
    ThreadPool(int numThreads) : stop(false) {

        for (int i = 0; i < numThreads; i++) {

            workers.emplace_back([this]() {

                while (true) {

                    function<void()> task;

                    {
                        unique_lock<mutex> lock(mtx);

                        cv.wait(lock, [this]() {
                            return stop || !tasks.empty();
                        });

                        if (stop && tasks.empty()) {
                            return;
                        }

                        task = move(tasks.front());
                        tasks.pop();
                    }

                    try {
                        task();
                    }
                    catch (const exception& e) {
                        cerr << "Task error: " << e.what() << endl;
                    }
                    catch (...) {
                        cerr << "Unknown task error" << endl;
                    }
                }
            });
        }
    }

    // 添加任务
    void enqueue(function<void()> task) {

        {
            lock_guard<mutex> lock(mtx);

            if (stop) {
                throw runtime_error("ThreadPool is stopped");
            }

            tasks.push(move(task));
        }

        cv.notify_one();
    }

    // 关闭线程池
    ~ThreadPool() {

        {
            lock_guard<mutex> lock(mtx);
            stop = true;
        }

        cv.notify_all();

        for (auto& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }

        cout << "Thread pool stopped." << endl;
    }
};


// ==================== 字符串处理函数 ====================

// 去掉字符串前后的空格和制表符
void trim(string& s) {

    size_t first = s.find_first_not_of(" \t");

    if (first == string::npos) {
        s.clear();
        return;
    }

    size_t last = s.find_last_not_of(" \t");

    s = s.substr(first, last - first + 1);
}


// ==================== 客户端处理函数 ====================

void handleClient(int client_fd) {

    const size_t MAX_HEADER_SIZE = 16 * 1024;
    const size_t MAX_BODY_SIZE = 1024 * 1024;

    // 设置客户端 Socket 接收和发送超时
    struct timeval timeout;
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;

    // 接收超时
    if (setsockopt(
        client_fd,
        SOL_SOCKET,
        SO_RCVTIMEO,
        &timeout,
        sizeof(timeout)
    ) == -1) {
        perror("setsockopt SO_RCVTIMEO");
        close(client_fd);
        return;
    }

    // 发送超时
    if (setsockopt(
        client_fd,
        SOL_SOCKET,
        SO_SNDTIMEO,
        &timeout,
        sizeof(timeout)
    ) == -1) {
        perror("setsockopt SO_SNDTIMEO");
        close(client_fd);
        return;
    }

    string request;
    char buffer[1024];

    // 1. 接收 HTTP 请求头
    size_t header_end = string::npos;

    while ((header_end = request.find("\r\n\r\n")) == string::npos) {

        ssize_t n = recv(client_fd, buffer, sizeof(buffer), 0);

        if (n < 0 && errno == EINTR) {
            continue;
        }

       if (n == 0) {
            cout << "Client disconnected, fd = "
                 << client_fd << endl;

            close(client_fd);
            return;
        }

        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                cout << "Client receive timeout, fd = "
                     << client_fd << endl;
            }
            else {
                perror("recv");
            }

            close(client_fd);
            return;
        }

        request.append(buffer, static_cast<size_t>(n));

        header_end = request.find("\r\n\r\n");

        if (header_end == string::npos &&
            request.size() > MAX_HEADER_SIZE) {

            cout << "HTTP header too large!" << endl;
            close(client_fd);
            return;
        }

        if (header_end != string::npos &&
            header_end > MAX_HEADER_SIZE) {

            cout << "HTTP header too large!" << endl;
            close(client_fd);
            return;
        }
    }

    cout << "\n========== HTTP Request ==========" << endl;
    cout << request << endl;

    // 2. 分离请求头和已经收到的请求体
    string header_part = request.substr(0, header_end);

    string request_body = request.substr(header_end + 4);

    // 3. 解析请求行
    istringstream request_stream(header_part);

    string request_line;
    getline(request_stream, request_line);

    if (!request_line.empty() && request_line.back() == '\r') {
        request_line.pop_back();
    }

    istringstream line_stream(request_line);

    string method;
    string path;
    string version;

    line_stream >> method >> path >> version;

    cout << "Method: " << method << endl;
    cout << "Path: " << path << endl;
    cout << "Version: " << version << endl;

    // 4. 解析 HTTP 请求头
    map<string, string> headers;

    string header_line;

    while (getline(request_stream, header_line)) {

        if (!header_line.empty() && header_line.back() == '\r') {
            header_line.pop_back();
        }

        if (header_line.empty()) {
            break;
        }

        size_t pos = header_line.find(':');

        if (pos == string::npos) {
            continue;
        }

        string key = header_line.substr(0, pos);
        string value = header_line.substr(pos + 1);

        trim(key);
        trim(value);

        // 请求头名称统一转换为小写
        transform(key.begin(), key.end(), key.begin(),
            [](unsigned char c) {
                return static_cast<char>(tolower(c));
            });

        if (!key.empty()) {
            headers[key] = value;
        }
    }

    // 5. 打印请求头
    cout << "\n========== Parsed Headers ==========" << endl;

    for (const auto& header : headers) {
        cout << header.first << ": "
             << header.second << endl;
    }

    // 6. 获取 Content-Length
    size_t content_length = 0;

    if (headers.count("content-length")) {

        try {
            const string& length_text = headers["content-length"];

            size_t parsed_length = 0;

            unsigned long long length_value = stoull(
                length_text,
                &parsed_length
            );

            if (parsed_length != length_text.size()) {
                throw invalid_argument("Invalid Content-Length");
            }

            if (length_value > MAX_BODY_SIZE) {

                cout << "Request body too large!" << endl;

                // 构造统一格式的 JSON 错误响应
                string error_body =
                    R"({"code":413,"message":"Request body too large","data":{}})";

                string error_response =
                    "HTTP/1.1 413 Payload Too Large\r\n"
                    "Content-Type: application/json; charset=utf-8\r\n"
                    "Content-Length: " + to_string(error_body.size()) + "\r\n"
                    "Connection: close\r\n"
                    "\r\n" +
                    error_body;

                // 发送完整响应
                size_t total_sent = 0;

                while (total_sent < error_response.size()) {

                    ssize_t n = send(
                        client_fd,
                        error_response.data() + total_sent,
                        error_response.size() - total_sent,
                        MSG_NOSIGNAL
                    );

                    if (n < 0 && errno == EINTR) {
                        continue;
                    }

                    if (n <= 0) {
                        break;
                    }

                    total_sent += static_cast<size_t>(n);
                }

                close(client_fd);
                return;
            }

            content_length = static_cast<size_t>(length_value);
        }
        catch (...) {
            cout << "Invalid Content-Length!" << endl;
            close(client_fd);
            return;
        }
    }

    // 7. 检查已经接收到的请求体长度
    if (request_body.size() > content_length) {
        request_body.resize(content_length);
    }

    // 8. 继续接收剩余请求体
    while (request_body.size() < content_length) {

        size_t remaining = content_length - request_body.size();

        size_t recv_size = min(sizeof(buffer), remaining);

        ssize_t n = recv(
            client_fd,
            buffer,
            recv_size,
            0
        );

        if (n < 0 && errno == EINTR) {
            continue;
        }

        if (n == 0) {
        cout << "Client disconnected while sending body, fd = "
             << client_fd << endl;

        close(client_fd);
        return;
        }

        if (n < 0) {

            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                cout << "Client body receive timeout, fd = "
                     << client_fd << endl;
            }
            else {
                perror("recv body");
            }

            close(client_fd);
            return;
        }

        request_body.append(buffer, static_cast<size_t>(n));
    }

    // 9. 打印请求体
    cout << "\n========== HTTP Body ==========" << endl;
    cout << request_body << endl;
    cout << "Body length: " << request_body.size() << endl;

    // 10. HTTP 路由处理
    string response_body;
    string status;

    handleRoute(
        method,
        path,
        request_body,
        response_body,
        status
    );

    // 11. 构造 HTTP 响应报文
    string response =
        "HTTP/1.1 " + status + "\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Content-Length: " + to_string(response_body.size()) + "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        response_body;

    // 12. 发送完整响应
    size_t total_sent = 0;

    while (total_sent < response.size()) {

        ssize_t n = send(
            client_fd,
            response.data() + total_sent,
            response.size() - total_sent,
            MSG_NOSIGNAL
        );

        if (n < 0 && errno == EINTR) {
            continue;
        }

        if (n <= 0) {
            break;
        }

        total_sent += static_cast<size_t>(n);
    }

    // 13. 关闭客户端连接
    close(client_fd);

    cout << "HTTP response sent." << endl;
}


// ==================== 服务器主函数 ====================

int main() {
      
    // 初始化日志系统
    Logger& logger = Logger::getInstance();

    if (!logger.init("server.log"))
    {
        cerr << "Failed to initialize logger." << endl;
        return 1;
    }

    logger.log(LogLevel::INFO, "Logger initialized successfully.");
      
    // 1. 初始化 MySQL 连接池
    MysqlConnectionPool& mysql_pool =
        MysqlConnectionPool::getInstance();

    const char* db_password = getenv("DB_PASSWORD");

    if (db_password == nullptr || db_password[0] == '\0') {
        logger.log(
            LogLevel::ERROR,
            "DB_PASSWORD environment variable is not set."
        );
        cerr << "Database password is not configured." << endl;
        return 1;
    }

    if (!mysql_pool.init(
        "127.0.0.1",
        "cpp_app",
        db_password,
        "cpp_http_server",
        3306,
        4
    )) {
        cerr << "MySQL connection pool initialization failed"
             << endl;
        return 1;
    }

    logger.log(
        LogLevel::INFO,
        "MySQL connection pool initialized successfully."
    );

    logger.log(
        LogLevel::INFO,
        "MySQL connection pool size: 4"
    );
    // 2. 创建线程池
    ThreadPool pool(4);

    // 3. 创建监听套接字
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    // 允许端口复用
    int opt = 1;

    setsockopt(
        server_fd,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt)
    );

    // 4. 设置服务器地址
    sockaddr_in server_addr{};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8081);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // 5. 绑定端口
    if (bind(
        server_fd,
        (sockaddr*)&server_addr,
        sizeof(server_addr)
    ) == -1) {

        perror("bind");
        close(server_fd);
        return 1;
    }

    // 6. 开始监听
    if (listen(server_fd, 128) == -1) {

        perror("listen");
        close(server_fd);
        return 1;
    }

    logger.log(
        LogLevel::INFO,
        "Server is listening on port 8081..."
    );

    logger.log(
        LogLevel::INFO,
        "Thread pool size: 4"
    );

    // 7. 注册 SIGINT 信号处理
    struct sigaction sa {};

    sa.sa_handler = handleSignal;

    sigemptyset(&sa.sa_mask);

    // 不设置 SA_RESTART，让 accept 被信号中断
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, nullptr) == -1) {

        perror("sigaction");
        close(server_fd);
        return 1;
    }

    logger.log(
        LogLevel::INFO,
        "Graceful shutdown is enabled."
    );

    // 8. 接收客户端连接
    while (server_running) {

        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(
            server_fd,
            (sockaddr*)&client_addr,
            &client_len
        );

        if (client_fd == -1) {

            if (errno == EINTR) {

                // 收到了 Ctrl+C，退出循环
                if (!server_running) {
                    cout << "\nShutdown signal received." << endl;
                    break;
                }

                // 其他信号中断，继续等待
                continue;
            }

            perror("accept");
            break;
        }

        // 检查是否在 accept 成功后收到了退出信号
        if (!server_running) {
            close(client_fd);
            break;
        }

      logger.log(
        LogLevel::INFO,
        "New client connected, fd = " + to_string(client_fd)
    );

        // 9. 将任务交给线程池
        try {

            pool.enqueue([client_fd]() {
                handleClient(client_fd);
            });

        }
        catch (const exception& e) {

            logger.log(
                LogLevel::ERROR,
                string("Enqueue failed: ") + e.what()
            );
            close(client_fd);
        }
    }

    // 10. 关闭监听套接字
    close(server_fd);

    cout << "Server socket closed." << endl;
    cout << "Waiting for worker threads to finish..." << endl;

    // main 返回时，ThreadPool 析构函数自动执行
    // 它会通知工作线程停止，并 join 所有工作线程

    return 0;
}
