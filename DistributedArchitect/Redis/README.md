# Redis Learning
---

## 学习原则：抓核心，略边缘

| 核心 20%（必须掌握） | 边缘 80%（暂时跳过） |
|---------------------|---------------------|
| 数据结构实现 | 集群运维、哨兵配置 |
| 单线程模型 & IO 多路复用 | 主从复制细节 |
| 持久化机制 | 复杂的事务场景 |
| 内存淘汰策略 | 模块开发 |
| 缓存设计模式 | 源码的完整阅读 |

---

## 7 天学习计划

### Day 1：全局认知 + 数据结构（字符串 & 列表）

**目标**：理解 Redis 为什么快，掌握 SDS 和 quicklist

**上午（2h）**：
- 阅读 [Redis 设计与实现 - 数据结构与对象](http://redisbook.com/) 第 2、3 章
- 重点：SDS（简单动态字符串）vs C 字符串的区别

**下午（2h）**：
- 阅读 quicklist、ziplist 的实现原理
- 动手：用 `redis-cli` 观察 `DEBUG OBJECT key` 的编码变化

```bash
# 观察编码转换
LPUSH mylist a b c
DEBUG OBJECT mylist  # 看 encoding 字段

# 插入大量元素后再次观察
LPUSH mylist $(seq 1 10000)
DEBUG OBJECT mylist
```

**晚上（1h）**：
- 整理笔记：画 SDS 结构图、quicklist 结构图

---

### Day 2：哈希 & 有序集合（zset）

**目标**：理解 dict 和跳表（skiplist），这是面试最高频考点

**上午（2h）**：
- 哈希：渐进式 rehash 原理（重点！）
- 阅读 dict.c 的核心逻辑（rehash 的触发时机和过程）

**下午（2h）**：
- **跳表（Skiplist）**：zset 的核心实现
- 为什么用跳表不用红黑树？（面试常问）
- 阅读 `t_zset.c` 中的 `zslInsert` 逻辑

**动手实验**：
```bash
# 观察 zset 编码变化
ZADD myzset 1 a 2 b 3 c
DEBUG OBJECT myzset  # ziplist

# 超过阈值后变成 skiplist
ZADD myzset $(seq 1 1000 | awk '{print $1" "$1}')
DEBUG OBJECT myzset
```

**晚上（1h）**：
- 手写跳表插入过程（纸笔模拟）
- 对比：跳表 vs 红黑树的查询复杂度、实现复杂度

---

### Day 3：单线程模型 & IO 多路复用 ⭐

**目标**：理解 Redis 并发处理的核心设计

**上午（2h）**：
- 阅读 `ae.c`（Redis 的事件循环核心）
- 理解：为什么单线程能处理 10K+ QPS？

**核心概念**：
- 文件事件（file event）：处理客户端请求
- 时间事件（time event）：处理过期键、持久化等
- IO 多路复用：epoll/kqueue/select 的封装

**下午（2h）**：
- 深入：命令执行流程图
  ```
  客户端 → 连接建立 → 读事件触发 → 命令解析 → 执行 → 写缓冲区 → 写事件触发 → 发送响应
  ```

- 理解：为什么大 Key 会阻塞？（单线程执行命令的本质）

**晚上（1h）**：
- 阅读 [Redis 事件机制详解](https://draveness.me/redis-io-multiplexing/)
- 整理：Redis 单线程模型的优缺点

---

### Day 4：持久化机制（RDB & AOF）

**目标**：理解两种持久化的实现原理和取舍

**上午（2h）**：RDB
- `rdbSave` 的实现：fork + COW（写时复制）
- 为什么 RDB 恢复快但可能丢数据？
- `bgsave` 的执行流程

**下午（2h）**：AOF
- AOF 追加写、rewrite 机制（重点！）
- `bgrewriteaof` 的执行流程
- 混合持久化（Redis 4.0+）

**对比实验**：
```bash
# 配置 AOF 每秒刷盘
appendfsync everysec

# 观察 AOF 文件增长
cat appendonly.aof

# 手动触发 rewrite
BGREWRITEAOF
```

**晚上（1h）**：
- 整理：RDB vs AOF 的选择策略
- 面试题：如果 AOF 文件损坏了怎么办？

---

### Day 5：过期策略 & 内存淘汰 ⭐

**目标**：理解 Redis 内存管理的核心机制

**上午（2h）**：过期键删除策略
- 惰性删除（访问时检查）
- 定期删除（定时任务）
- 为什么不用定时删除？

**下午（2h）**：内存淘汰策略
- 8 种淘汰策略的底层实现（`evict.c`）
- LRU vs LFU 的实现差异（Redis 的近似实现）
- `maxmemory-policy` 的选择建议

**深入阅读**：
- Redis LRU 实现：24bit 的 lru 字段、取样淘汰

**晚上（1h）**：
- 面试题：MySQL 有 2000w 数据，Redis 只有 20w，如何保证热点数据在 Redis？

---

### Day 6：缓存设计模式 & 实战问题

**目标**：掌握缓存使用的核心模式

**上午（2h）**：经典问题
- 缓存穿透、击穿、雪崩的区别和解决方案
- 大 Key 问题：如何发现？如何拆分？
- 热 Key 问题：本地缓存 + Redis 集群

**下午（2h）**：一致性模式
- Cache Aside（最常用）
- Read/Write Through
- Write Behind

**动手**：
```bash
# 用 redis-cli --hotkeys 查找热 key（需要配置）
# 用 redis-cli --bigkeys 查找大 key
```

**晚上（1h）**：
- 整理：自己项目中的缓存使用场景，设计一个防雪崩方案

---

### Day 7：源码精读 + 面试总结

**目标**：串联知识，形成体系

**上午（2h）**：精读核心源码
- `networking.c`：客户端连接处理
- `server.c`：`serverCron` 时间事件
- 选读一个命令的实现（如 `GET`、`SET`）

**下午（2h）**：高频面试题整理
1. Redis 为什么这么快？（IO 多路复用 + 内存操作 + 高效数据结构）
2. 单线程模型有什么好处？（无锁、原子性、避免上下文切换）
3. 持久化怎么选？（数据敏感用 AOF，允许丢失用 RDB，混合最佳）
4. 缓存和数据库一致性怎么保证？（Cache Aside + 延迟双删）

**晚上（1h）**：
- 画一张完整的 Redis 架构脑图
- 写一篇学习总结（费曼学习法）

---

## 推荐资源（优先级排序）

| 资源 | 用途 | 时间 |
|------|------|------|
| 《Redis 设计与实现》（黄健宏） | 核心理论 | 贯穿全程 |
| [Redis 源码](https://github.com/redis/redis) | 验证原理 | Day 3、7 |
| [Redis 作者 antirez 博客](http://antirez.com/) | 设计思想 | 选读 |
| [极客时间 - Redis 核心技术与实战](https://time.geekbang.org/column/intro/100056701) | 快速入门 | Day 1 辅助 |

---

## 每日检查清单

```
□ 当天知识点能用自己的话讲出来
□ 至少动手实验 2 个命令
□ 画了至少 1 张结构图
□ 记录了 3 个面试考点
```

---

## 关键取舍说明

**这一周不学的**（但知道存在即可）：
- 集群模式（Cluster）：配置复杂，面试问得少
- 哨兵（Sentinel）：原理简单，用时再查
- Lua 脚本：语法简单，用时再学
- Redis Module：高级扩展，非核心

**如果还有时间**，第 7 天晚上可以快速浏览集群的哈希槽概念。

---

