# Linux C++ 多线程 HTTP 服务器

基于 C++11 和 Linux Socket API 实现的轻量级 HTTP 服务端，支持多线程并发请求、线程池任务调度、MySQL 数据持久化、用户注册登录、数据库连接池、bcrypt 密码哈希和日志记录。

## 一、项目介绍

本项目从底层 TCP Socket 通信开始，实现了一个具备基本业务能力的 Linux C++ HTTP 服务器。

服务器采用分层设计，将 HTTP 请求处理、路由分发、业务逻辑和数据库访问分离，并通过线程池和 MySQL 连接池提升并发处理能力。

项目实现了用户注册、登录等基础业务，并针对数据库安全、异常请求、客户端超时和服务器退出等场景进行了处理。

## 二、核心功能

- **HTTP 服务**：基于 Linux Socket API 实现 TCP 通信、HTTP 请求接收、解析和响应。
- **多线程处理**：使用固定大小线程池处理客户端请求，避免每个请求都创建新线程。
- **HTTP 路由**：支持 GET、POST 请求及不同路由的分发。
- **用户注册**：支持用户注册、参数校验和重复用户名检测。
- **用户登录**：验证用户凭据，统一处理登录成功和失败响应。
- **MySQL 持久化**：通过 MySQL C API 实现用户数据存储和查询。
- **数据库连接池**：复用数据库连接，支持连接健康检查、失效连接重建和连接池容量管理。
- **SQL 注入防护**：使用 Prepared Statement 执行数据库操作。
- **密码安全**：使用 bcrypt 对用户密码进行哈希存储和验证。
- **日志系统**：记录服务器运行状态、业务操作和异常信息，同时输出到终端和日志文件。
- **异常处理**：处理非法 JSON、超大请求体、数据库异常和客户端接收超时等情况。
- **优雅退出**：捕获 SIGINT 信号，停止接收新请求并等待工作线程完成任务。

## 三、技术栈

| 技术 | 用途 |
|---|---|
| C++11 | 核心开发语言 |
| Linux Socket API | TCP 网络通信 |
| HTTP | 应用层通信协议 |
| std::thread | 多线程处理 |
| mutex | 线程同步和共享资源保护 |
| condition_variable | 线程间任务通知 |
| Thread Pool | 工作线程管理 |
| MySQL 8 | 数据持久化 |
| MySQL C API | 数据库访问 |
| Prepared Statement | 参数化 SQL 查询 |
| bcrypt | 密码哈希 |
| CMake | 项目构建 |
| RAII | 数据库连接等资源管理 |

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

```text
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
├── sql/
│   ├── init.sql
│   └── create_user.sql
│
├── build/              # CMake 构建目录（不提交）
├── client.cpp          # 测试客户端源码
├── run.sh              # 自动编译和启动脚本
├── CMakeLists.txt
├── README.md
└── .gitignore
```

## 六、运行环境及依赖

### 运行环境

- Ubuntu Linux
- GCC，支持 C++11
- CMake 3.16+
- MySQL 8.0+

### 安装依赖

```bash
sudo apt update

sudo apt install build-essential cmake default-libmysqlclient-dev libcrypt-dev nlohmann-json3-dev
```

## 七、数据库配置

项目使用 MySQL 保存用户信息。下载项目后，需要先初始化数据库，再创建项目专用的 MySQL 用户。

### 1. 创建数据库和数据表

在项目根目录执行：

```bash
sudo mysql < sql/init.sql
```

该脚本会创建：

- 数据库：`cpp_http_server`
- 数据表：`users`

用户表结构：

| 字段 | 类型 | 说明 |
|---|---|---|
| id | INT | 自增主键 |
| username | VARCHAR(50) | 用户名，唯一 |
| password_hash | VARCHAR(255) | bcrypt 密码哈希 |
| created_at | TIMESTAMP | 用户创建时间 |

### 2. 设置自己的 MySQL 密码

打开数据库账号配置文件：

```bash
nano sql/create_user.sql
```

将其中的 `YOUR_PASSWORD` 替换为自己设置的密码。

执行：

```bash
sudo mysql < sql/create_user.sql
```

该脚本会创建专用数据库用户 `cpp_app`，并授予项目所需的 SELECT、INSERT、UPDATE 权限。

注意：

- 请使用自己的密码，不要使用项目作者的数据库密码。
- 不要将包含真实密码的 `create_user.sql` 提交到公开仓库。
- 如果重复执行创建用户语句，MySQL 可能提示用户已存在；已有账号可以直接使用，或根据实际情况调整账号配置。
- 数据库账号的主机配置为 `127.0.0.1`，需要与项目连接池配置保持一致。

## 八、编译与运行

在项目根目录执行：

```bash
chmod +x run.sh
./run.sh
```

`run.sh` 会自动完成：

1. 配置 CMake。
2. 编译项目。
3. 安全读取 MySQL 数据库密码。
4. 启动 HTTP 服务器。

运行时会提示：

```text
Enter your MySQL cpp_app password:
```

输入刚才设置的 MySQL 密码即可。输入时终端不会显示字符，这是正常的安全输入行为。

服务器默认监听：

```text
0.0.0.0:8081
```

停止服务器：

```text
Ctrl + C
```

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

### 3. 统一 JSON 响应结构

```json
{
    "code": 0,
    "data": {
        "username": "testuser"
    },
    "message": "Login Successful"
}
```

服务器统一使用 JSON 格式返回业务响应，包含 `code`、`message` 和 `data` 字段。

HTTP 状态码与 JSON 中的业务 `code` 分别承担不同职责。

## 十、测试情况

项目已完成以下功能和异常场景测试。

### 1. HTTP 基础功能测试

| 测试场景 | 预期结果 | 测试结果 |
|---|---|---|
| 首页 GET 请求 | 正常返回 | 通过 |
| `/hello` GET 请求 | 正常返回 | 通过 |
| 用户注册 | 注册成功 | 通过 |
| 用户登录 | 登录成功 | 通过 |
| 错误密码登录 | 拒绝登录 | 通过 |
| 重复用户名注册 | 返回冲突响应 | 通过 |
| 不存在的路由 | 404 Not Found | 通过 |
| 不支持的请求方法 | 405 Method Not Allowed | 通过 |

### 2. HTTP 状态码测试

已验证以下状态码处理：

| 状态码 | 含义 | 测试场景 |
|---|---|---|
| 200 | OK | 正常请求 |
| 201 | Created | 用户注册成功 |
| 400 | Bad Request | 非法 JSON 或请求参数错误 |
| 401 | Unauthorized | 登录认证失败 |
| 404 | Not Found | 不存在的路由 |
| 405 | Method Not Allowed | 不支持的请求方法 |
| 409 | Conflict | 用户名重复 |
| 413 | Payload Too Large | 请求体超过限制 |
| 500 | Internal Server Error | 服务器内部或数据库异常处理 |

### 3. 数据库及安全测试

- MySQL 连接和用户数据持久化测试通过。
- 注册和登录数据库操作测试通过。
- MySQL 连接池并发访问测试通过。
- 使用 `SHOW PROCESSLIST` 检查连接池连接，观察到多个 `cpp_app` 连接处于空闲状态。
- SQL 注入登录测试：使用 `' OR '1'='1` 作为输入，登录被正确拒绝，返回 401。
- SQL 注入注册测试：特殊字符串作为普通用户名数据处理，没有被当作 SQL 语句执行。
- 非法 JSON 请求测试：服务器返回 400，未发生崩溃。

### 4. 并发测试

使用 curl 和 xargs 进行并发登录请求测试：

```bash
seq 1 20 | xargs -P 10 -I {} curl -s \
-X POST http://127.0.0.1:8081/login \
-H "Content-Type: application/json" \
-d '{"username":"finaltest","password":"123456"}'
```

测试结果：

- 请求总数：20
- 最大并发执行数：10
- 成功请求：20
- 失败请求：0

该测试验证了当前场景下服务器的并发请求处理能力，不代表已经完成高负载压力测试。

### 5. 异常请求及超时测试

- 超大请求体测试：发送 1,048,577 字节的请求体，服务器正确返回 `413 Payload Too Large`。
- 客户端接收超时测试：使用 `nc` 建立 TCP 连接但不发送 HTTP 请求，等待超时后服务器记录接收超时日志并关闭连接。
- 数据库连接异常处理测试：验证数据库连接失败时的错误处理。
- 客户端断开及异常请求场景得到相应处理。

### 6. 优雅退出测试

- 使用 `Ctrl + C` 触发 SIGINT 信号。
- 服务器停止接收新请求。
- 线程池执行关闭流程并等待工作线程退出。
- 观察到 `Thread pool stopped.` 日志。
- 服务器退出后监听端口释放。
- 再次启动服务器并访问接口成功。

## 十一、项目技术亮点

1. **线程池并发处理**：使用固定数量的工作线程和任务队列管理客户端请求，减少频繁创建线程的开销。
2. **线程同步**：使用 mutex 和 condition_variable 实现线程安全的任务队列。
3. **MySQL 连接池**：复用数据库连接，支持连接健康检查、失效连接重建和连接池容量管理。
4. **RAII 资源管理**：通过资源管理对象自动归还数据库连接，降低资源泄漏风险。
5. **SQL 注入防护**：使用 Prepared Statement 绑定 SQL 参数。
6. **密码安全存储**：使用 bcrypt 对用户密码进行哈希存储和验证，不保存明文密码。
7. **分层架构**：采用 Router、Service、DAO 分层设计，降低模块耦合。
8. **日志系统**：记录运行状态和异常信息，便于问题排查。
9. **优雅退出**：通过 SIGINT 信号处理和线程池关闭流程，避免直接终止工作线程。
10. **异常处理**：对非法 JSON、超大请求体、客户端超时和数据库异常进行处理。

## 十二、后续优化方向

- 使用 epoll 实现高并发 IO 多路复用。
- 支持 HTTP Keep-Alive 长连接。
- 完善整体请求处理时间限制和超时管理。
- 增加接口鉴权和 Token 认证。
- 将数据库主机、端口、用户名等配置进一步抽离，支持统一配置管理。
- 增加自动化测试框架。
- 开展更大规模的并发压力测试，并分析吞吐量和响应延迟。


