# HuaDB 项目笔记

> 上次对话时间: 2026-07-07
> 存储位置: `~/.claude/projects/-home-myz-MyzDB/memory/`

---

## 项目来源
- **GitHub**: https://github.com/thu-db/huadb
- **课程**: dbgroup.cs.tsinghua.edu.cn/ligl/courses_cn.html

## 项目结构
```
src/
├── bin/           # CLI 入口 (shell.cpp, client.cpp, server.cpp)
├── binder/       # SQL 绑定器 (解析 SQL + 绑定到 schema)
├── catalog/      # 元数据管理 (表/索引/列定义)
├── common/       # 公共组件 (types.h, bitmap, string_util 等)
├── database/     # 核心引擎 (DatabaseEngine 主类)
├── executors/    # 查询执行器 (学生实现)
├── log/          # 日志系统 (学生实现)
├── operators/    # 物理算子 (scan, join, aggregate 等)
├── optimizer/    # 查询优化器 (学生实现)
├── planner/      # 查询规划器 (生成物理计划)
├── storage/      # 存储引擎 (学生实现)
├── table/        # 表管理 (学生实现)
└── transaction/  # 事务控制 (学生实现)
```

## 数据流
```
SQL → binder → planner → operators → storage/transaction
```

## 学生需要实现的 6 个模块
1. **storage** - 存储引擎
2. **table** - 表管理
3. **executors** - 查询执行器
4. **transaction** - 事务控制
5. **log** - 日志系统
6. **optimizer** - 查询优化器

## 第三方依赖 (third_party/)
```
third_party/
├── argparse/      # 命令行解析器
├── fmt/          # 字符串格式化
├── libfort/      # 表格输出
├── libpg_query/  # PostgreSQL 语法解析器
└── linenoise/    # 交互式命令行
```
- **注意**: libfort 的 include 路径是 `libfort/lib`，不是根目录

## 构建方式
```bash
cd /home/myz/MyzDB
mkdir -p build && cd build
cmake .. && make -j$(nproc)
```

## 各模块功能

| 模块 | 功能 |
|------|------|
| bin | CLI 入口，交互式 shell |
| binder | 将 SQL 绑定到 schema 对象，验证表名/列名 |
| catalog | 管理数据库元数据（表、索引、列定义） |
| common | 公共组件（类型定义、工具函数） |
| database | 核心引擎，主入口，处理 DDL/DML/事务 |
| operators | 物理算子（scan、join、aggregate 等） |
| planner | 将逻辑计划转为物理执行计划 |

## 已完成的工作

### 支撑模块 (从 huadb 仓库移植)
- bin, binder, catalog, common, database, operators, planner

### 第三方库 (从 huadb 仓库获取)
- 从 `https://github.com/thu-db/huadb` 的 `third_party/` 目录获取完整依赖

### 修复的问题
1. **RecordHeader 私有成员访问**: 添加 `SetDeleted()`, `SetXmin()`, `SetXmax()`, `SetCid()` 方法，并将 `TablePage` 设为 friend class
2. **std::optional<Rid> hash 问题**: lock_manager 使用复杂数据结构导致编译错误，简化为 stub 实现
3. **hash_join_executor 模板错误**: 修复了无效的 `std::unordered_map` 模板参数
4. **limit_executor const 成员修改**: 移除了对 const成员的修改
5. **optimizer includes**: 添加了 `SeqScanOperator`, `ColumnValue`, `Comparison` 的头文件
6. **方法名错误**: `GetTableDbOid` → `GetDatabaseOid`
7. **Rid 结构体**: 添加了 `operator==` 和 `hash<Rid>` 特化

### CMakeLists.txt 结构
- 根目录: `/home/myz/MyzDB/CMakeLists.txt`
- src 目录: `/home/myz/MyzDB/src/CMakeLists.txt`
- third_party 目录: `/home/myz/MyzDB/third_party/CMakeLists.txt`
- cmake 目录: `/home/myz/MyzDB/cmake/enable_cmp0048.cmake`

## 构建产物
```
build/bin/
├── client         # 客户端应用
├── huadb-parser   # SQL 解析器
├── server         # 数据库服务器
└── shell          # 交互式 shell
```

---

*此文件由 Claude Code 自动生成，源文件保存在 `~/.claude/projects/-home-myz-MyzDB/memory/`*
