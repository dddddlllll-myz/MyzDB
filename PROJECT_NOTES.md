# HuaDB 项目笔记

> 上次对话时间: 2026-06-02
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

## 构建方式
```bash
make lab1-debug
make shell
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
- 从 huadb 仓库移植了支撑模块到本地 `src/` 目录
- 支撑模块: bin, binder, catalog, common, database, operators, planner

---

*此文件由 Claude Code 自动生成，源文件保存在 `~/.claude/projects/-home-myz-MyzDB/memory/`*