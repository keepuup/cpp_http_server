
#!/bin/bash

# 获取脚本所在目录
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"

# 编译项目
cd "$PROJECT_DIR" || exit 1

echo "Building project..."
cmake -S . -B build
if [ $? -ne 0 ]; then
    echo "CMake configuration failed."
    exit 1
fi

cmake --build build -j
if [ $? -ne 0 ]; then
    echo "Build failed."
    exit 1
fi

# 安全读取数据库密码，不显示输入内容
echo
read -s -p "Enter your MySQL cpp_app password: " DB_PASSWORD
echo

if [ -z "$DB_PASSWORD" ]; then
    echo "Database password cannot be empty."
    exit 1
fi

export DB_PASSWORD

# 启动服务器
echo "Starting server..."
cd "$PROJECT_DIR/build" || exit 1
exec ./server
