# 医院诊疗信息管理系统（Qt + MySQL）

Qt 6.7.3 Widgets / Qt SQL 项目，使用 `QMYSQL` 驱动和 MySQL 数据库 `hospital_db`。程序连接参数在 `databasemanager.cpp` 的 `DatabaseManager::connect()` 中修改。需先执行 `database.sql`，且部署环境须安装匹配的 Qt MySQL 驱动插件。

默认演示登录：admin / admin123。程序会在数据库连接成功后确保数据表及演示用户、科室存在。将 `mainwindow.cpp` 顶部的开发者占位信息替换为学号和姓名。

## MVC 与代码文件

- `loginwindow.ui`：登录界面 UI 文件；主管理界面由 `MainWindow` 在代码中创建。
- `MainWindow`：界面和用户交互控制器，展示患者、医生、科室和操作日志视图。
- `PatientModel`：患者查询及 `QSqlTableModel` 数据模型。
- `DatabaseManager`：数据库连接、登录验证和操作日志写入。
- `database.sql`：MySQL 建库、建表与演示数据脚本。

在 Qt Creator 打开 `CMakeLists.txt`，选择 Qt 6.7.3 Kit 构建。患者查询按姓名、电话、诊断关键词过滤；各管理页支持新增、修改、删除，操作日志页支持查看和刷新。

