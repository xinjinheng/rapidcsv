@echo off
REM 构建脚本，用于编译和测试rapidcsv扩展功能

REM 设置构建类型
set CMAKE_BUILD_TYPE=Debug

REM 创建构建目录
if not exist build mkdir build
cd build

REM 运行CMake配置
echo 正在运行CMake配置...
cmake .. -DCMAKE_BUILD_TYPE=%CMAKE_BUILD_TYPE% -DRAPIDCSV_HAS_NLOHMANN_JSON=ON -DRAPIDCSV_HAS_PUGIXML=ON

REM 检查CMake配置是否成功
if %errorlevel% neq 0 (
    echo CMake配置失败
    cd ..
    exit /b %errorlevel%
)

REM 编译项目
echo 正在编译项目...
cmake --build .

REM 检查编译是否成功
if %errorlevel% neq 0 (
    echo 编译失败
    cd ..
    exit /b %errorlevel%
)

REM 运行示例程序
echo 正在运行扩展功能示例程序...
.\examples\Debug\ex101_extensions.exe

REM 检查示例程序是否成功运行
if %errorlevel% neq 0 (
    echo 示例程序运行失败
    cd ..
    exit /b %errorlevel%
)

cd ..
echo 构建和测试完成
pause