# 多线程聊天室（Qt）

基于 Qt Widgets、QTcpServer、QTcpSocket 和 JSON 的多人聊天室。客户端界面支持广播与私聊；服务器为每个 TCP 客户端分配一个工作线程，并在服务器界面维护在线用户和事件日志。

## 项目结构

- `ChatRoom.pro`：Qt Creator 的 `subdirs` 入口。
- `server/`：服务器界面、监听和每连接工作线程。
- `client/`：登录、聊天、广播、私聊和用户列表界面。
- `common/`：UTF-8 JSON 换行分帧协议与长度检查。
- `thread_demo/`：`QThread` 子类、`QSemaphore` 和 `QMutex` 生产者消费者示例。
- `tools/smoke_test.py`：多客户端黑盒检查脚本。
- `docs/实验报告草稿.md`：实验记录草稿和证据清单。

## 使用 Qt Creator 构建

使用 Qt 5.12.11 的 64 位 MinGW Kit 打开 `ChatRoom.pro`，构建服务器、客户端和 `semaphore_demo` 三个子项目。也兼容 Qt 6 的 MinGW Kit。不要把 Qt 5 和 Qt 6 的二进制目录混用。

服务器默认监听 IPv4 `0.0.0.0:45454`。先启动 `chat_server`，再运行多个 `chat_client` 实例；客户端默认连接 `127.0.0.1:45454`。同一服务器上的昵称不区分大小写且不能重复。

## 在 VS Code 中构建和运行

1. 用 VS Code 打开项目根目录 `D:\QT\test04`。
2. 按 `Ctrl+Shift+B`，选择 **Qt: Build all (Debug)**。工作区任务会依次用 qmake 配置并构建服务器、客户端和信号量示例。
3. 按 `Ctrl+Shift+P`，运行 **Terminal: Run Task**，选择 **Qt: Run server** 启动服务器，再选择 **Qt: Run client** 启动客户端。可以重复启动客户端任务以打开多个客户端窗口。
4. **Qt: Run semaphore demo** 可单独启动生产者/消费者示例。

`.vscode/tasks.json` 当前按本机 Qt 6.9.1 MinGW 安装路径配置。如果 Qt 或 MinGW 安装在其他位置，先更新任务中的 qmake、MinGW `bin` 和 Qt `plugins` 路径。任务使用项目 `build/Desktop_Qt_6_9_1_MinGW_64_bit-Debug/` 下的 Debug 可执行文件。由于本机 MinGW 的根 `subdirs` Makefile 递归构建曾报子进程初始化错误，任务会分别配置并直接构建三个子项目。

## 通信与线程说明

- TCP 使用 UTF-8、每行一个 JSON 对象的帧格式。解析器保留未收完整的尾部数据，可处理 TCP 粘包和拆包；单帧上限为 64 KiB，消息正文上限为 2000 字符。
- `QTcpServer`、服务器窗口、会话映射和用户列表都属于服务器 GUI 线程。每个 `ClientWorker` 移入专属 `QThread` 后，才在该线程中创建和使用对应的 `QTcpSocket`。
- 工作线程通过 queued signal 把解析后的 JSON 交给服务器 GUI 线程；服务器在线程安全的会话映射中完成路由，再通过 queued invocation 把待发送包交还给目标工作线程。共享用户列表不会被多个工作线程直接读写。
- 客户端 `QTcpSocket` 在 GUI 线程使用异步信号槽，不调用阻塞式 `waitForReadyRead`，界面事件循环不会等待网络响应。
- 服务器界面日志同时追加到启动目录的 `chat_server.log`，便于把断线、登录、广播和私聊记录作为实验观察依据。
- `thread_demo` 展示 `QThread` 子类的 `run()` 写法；服务器使用 `QObject::moveToThread()` 工作对象写法。示例用信号量计数可用/已用缓冲槽，用互斥锁保护队列本身。

## 运行多客户端检查

构建完成后，在仓库根目录运行（把路径替换为本机 Qt Creator 的实际构建产物路径）：

```powershell
python tools/smoke_test.py --server server/release/chat_server.exe --qt-bin "D:\software\QT\6.9.1\mingw_64\bin" --log-output test-results/chat_server.log
```

脚本启动隐藏服务器并检查端口冲突、三客户端同时在线、拆包/粘包、广播恰好一次、私聊隔离、正常退出、异常断线和重启重连。它在终端显示 PASS 项，并可将服务器事件日志保存在指定文件。作业视频仍需用桌面客户端录制真实界面和 Git 历史。

## 本地 Git

仓库保存项目实现的本地提交历史。若课程要求 GitHub 远端，请在你的 GitHub 账户下创建仓库、设置 remote 后再推送；当前目录没有已配置的远端。
