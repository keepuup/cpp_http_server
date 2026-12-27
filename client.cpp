
#include <iostream>
#include <string>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "protocol.h"

using namespace std;

int main() {

    // 1. 创建 TCP 套接字
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd == -1) {
        perror("socket");
        return 1;
    }

    // 2. 设置服务器地址
    sockaddr_in server_addr{};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // 3. 连接服务器
    if (connect(
        client_fd,
        (sockaddr*)&server_addr,
        sizeof(server_addr)
    ) == -1) {

        perror("connect");
        close(client_fd);
        return 1;
    }

    cout << "Connected to server" << endl;

    // 4. 连续发送三条消息
    string messages[] = {
        "Hello Server",
        "I am a C++ client",
        "This is the third message"
    };

    for (const string& message : messages) {

        // 发送消息
        if (!sendMessage(client_fd, message)) {
            cerr << "Send failed" << endl;
            close(client_fd);
            return 1;
        }

        cout << "Sent: " << message << endl;

        // 接收服务器响应
        string response;

        if (!recvMessage(client_fd, response)) {
            cerr << "Receive failed" << endl;
            close(client_fd);
            return 1;
        }

        cout << "Server response: "
             << response << endl;
    }

    // 5. 关闭连接
    close(client_fd);

    cout << "Connection closed" << endl;

    return 0;
}

