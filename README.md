# Linux C++ 多线程 HTTP 服务器

基于 C++11 和 Linux Socket API 实现的轻量级 HTTP 服务端，支持多线程并发请求、线程池任务调度、MySQL 数据持久化、用户注册登录、数据库连接池、密码哈希和日志记录。

## 一、项目介绍

本项目从底层 TCP Socket 通信开始，实现了一个具备基本业务能力的 Linux C++ HTTP 服务器。

服务器采用分层设计，将 HTTP 请求处理、路由分发、业务逻辑和数据库访问分离，并通过线程池和 MySQL 连接池提升并发处理能力。

## 二、核心功能

- **HTTP 服务**：基于 Linux Socket API 实现 HTTP 请求接收、解析和响应。
- **多线程处理**：使用线程池处理客户端请求，避免每个请求都创建新线程。
- **HTTP 路由**：支持 GET、POST 请求及不同路由的分发。
- **用户注册**：支持用户注册、参数校验和重复用户名检测。
- **用户登录**：验证用户凭据，统一处理登录成功和失败响应。
- **MySQL 持久化**：通过 MySQL C API 实现用户数据存储和查询。
- **数据库连接池**：复用数据库连接，支持连接健康检查、失效连接重建和连接池容量管理。
- **SQL 注入防护**：使用 Prepared Statement 执行数据库操作。
- **密码安全**：使用 bcrypt 对用户密码进行哈希存储和验证。
- **日志系统**：记录服务器运行状态、业务操作和异常信息。
- **优雅退出**：捕获 SIGINT 信号，停止接收新请求并等待工作线程完成任务。

## 三、技术栈

| 技术 | 用途 |
|---|---|
| C++11 | 核心开发语言 |
| Linux Socket API | TCP 网络通信 |
| HTTP | 应用层通信协议 |
| std::thread | 多线程处理 |
| mutex / condition_variable | 线程同步 |
| Thread Pool | 工作线程管理 |
| MySQL 8 | 数据持久化 |
| MySQL C API | 数据库访问 |
| Prepared Statement | 参数化 SQL 查询 |
| bcrypt | 密码哈希 |
| CMake | 项目构建 |
| RAII | 数据库连接自动归还等资源管理 |

## 四、项目架构

```text
Client
  |
  | HTTP Request
  v
Socket Server
  |
  v
Thread Pool
  |
  v
HTTP Request Handler
  |
  v
Router
  |
  v
Service Layer
  |
  v
DAO Layer
  |
  v
MySQL Connection Pool
  |
  v
MySQL Database
```

项目采用分层架构：

- **Server 层**：负责 Socket 通信、HTTP 请求处理和线程池调度。
- **Router 层**：负责根据请求路径和请求方法分发请求。
- **Service 层**：负责用户注册、登录等业务逻辑。
- **DAO 层**：负责数据库操作和连接池管理。
- **Common 层**：提供日志等公共功能。

## 五、项目目录

cpp_http_server/
├── include/
│   ├── Logger.h
│   ├── MysqlConnectionPool.h
│   ├── Router.h
│   ├── UserDao.h
│   └── UserService.h
│
├── src/
│   ├── server/
│   │   └── server.cpp
│   ├── router/
│   │   └── Router.cpp
│   ├── service/
│   │   └── UserService.cpp
│   ├── dao/
│   │   ├── UserDao.cpp
│   │   └── MysqlConnectionPool.cpp
│   └── common/
│       └── Logger.cpp
│
├── build/              # CMake 构建目录（不提交）
├── client.cpp          # 测试客户端
├── CMakeLists.txt
├── README.md
└── .gitignore


## 六、运行环境

- Ubuntu Linux
- GCC
- CMake 3.16+
- MySQL 8
- C++11

需要安装项目依赖：

```bash
sudo apt update
sudo apt install build-essential cmake default-libmysqlclient-dev libcrypt-dev nlohmann-json3-dev
```

## 七、数据库配置

创建数据库：

```sql
CREATE DATABASE cpp_http_server;
```

创建用户表：

```sql
USE cpp_http_server;

CREATE TABLE users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

还需要创建具有必要数据库权限的 MySQL 应用账号，并根据实际代码中的连接池配置设置数据库主机、端口、账号和密码。

**注意：不要将真实数据库密码提交到 GitHub。**

## 八、编译与运行

在项目根目录执行：

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

启动服务器：

```bash
./server
```

服务器监听端口：`8081`。

## 九、HTTP 接口

| 接口 | 方法 | 功能 |
|---|---|---|
| `/` | GET | 首页 |
| `/hello` | GET | 测试接口 |
| `/register` | POST | 用户注册 |
| `/login` | POST | 用户登录 |

### 1. 用户注册

```bash
curl -X POST http://127.0.0.1:8081/register \
-H "Content-Type: application/json" \
-d '{"username":"testuser","password":"123456"}'
```

### 2. 用户登录

```bash
curl -X POST http://127.0.0.1:8081/login \
-H "Content-Type: application/json" \
-d '{"username":"testuser","password":"123456"}'
```

统一 JSON 响应结构：

```json
{
    "code": 0,
    "data": {
        "username": "testuser"
    },
    "message": "Login Successful"
}
```

## 十、测试情况

目前已完成以下功能测试：

- 用户注册成功。
- 用户登录成功。
- 错误密码登录被拒绝。
- 重复用户名注册被拒绝。
- 不存在的路由返回 404。
- 不支持的请求方法返回 405。
- 数据库连接异常处理。
- MySQL 连接池并发访问测试。
- 20 个并发登录请求测试，最大并发执行数为 10，20 个请求全部成功。
- SIGINT 信号触发优雅退出。
- 服务器退出后端口释放，并能够重新启动。

## 十一、项目技术亮点

1. 使用固定大小线程池管理客户端请求，减少线程频繁创建和销毁的开销。
2. 使用互斥锁和条件变量实现线程安全的任务队列。
3. 使用 MySQL 连接池复用数据库连接，并通过 RAII 管理连接归还。
4. 使用 Prepared Statement 降低 SQL 注入风险。
5. 使用 bcrypt 存储密码哈希，避免明文密码入库。
6. 采用 Router、Service、DAO 分层设计，提高代码可维护性。
7. 实现基于 SIGINT 的优雅退出机制，避免直接终止工作线程。

## 十二、后续优化方向

- 使用 epoll 实现高并发 IO 多路复用。
- 支持 HTTP Keep-Alive 长连接。
- 完善请求超时和异常处理机制。
- 增加接口鉴权和 Token 认证。
- 引入配置文件和环境变量管理数据库配置。
- 增加自动化测试和性能测试。
