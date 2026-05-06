# MyzDB
## 代码结构

-   binder: 语义解析模块
-   catalog: 系统表模块
-   common: 工具模块，包含字符串处理函数、异常相关类等
-   database: 数据库引擎
-   executors: 查询执行模块
-   log: 日志模块
-   operators: 查询计划树节点
-   optimizer: 优化器
-   planner: 查询计划生成模块
-   storage: 存储模块
-   table: 表相关类及函数
-   transaction: 事务模块

## 第三方库

本项目包含了如下第三方库代码：

- [argparse](https://github.com/p-ranav/argparse)：使用 C++17 编写的命令行解析器，可以轻松定义用户友好的命令行参数
- [fmt](https://github.com/fmtlib/fmt): 提供了类似 Python 的字符串插值功能，可以方便地将变量插入到字符串中
- [libfort](https://github.com/seleznevae/libfort): 用于在终端输出表格，提供了表格布局和样式设置的功能
- [libpg_query](https://github.com/duckdb/duckdb/tree/main/third_party/libpg_query): 由 DuckDB 改写的支持 PostgreSQL 语法的解析器，用于查询解析
- [linenoise](https://github.com/antirez/linenoise): 用于创建交互式命令行界面，简化了用户输入的处理和历史记录的管理
