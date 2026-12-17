# 第一阶段：基础认知实验

## 实验目标
- 搭建 Redis 环境
- 熟悉 Redis 基本命令
- 理解 Redis 单线程模型
- 测试 Redis 性能

## 实验 1：Redis 环境搭建

### 实验步骤
1. 安装 Redis
   ```bash
   # Ubuntu/Debian
   sudo apt update
   sudo apt install redis-server
   
   # CentOS/RHEL
   sudo yum install epel-release
   sudo yum install redis
   
   # macOS
   brew install redis
   ```

2. 启动 Redis 服务
   ```bash
   # 启动服务
   sudo systemctl start redis
   
   # 验证服务状态
   sudo systemctl status redis
   ```

3. 连接 Redis
   ```bash
   redis-cli
   ```

## 实验 2：基本命令操作

### 实验步骤
1. 字符串操作
   ```bash
   # 设置键值对
   SET name "Redis"
   
   # 获取值
   GET name
   
   # 自增
   SET counter 0
   INCR counter
   INCR counter
   GET counter
   ```

2. 列表操作
   ```bash
   # 添加元素
   LPUSH mylist "item1"
   LPUSH mylist "item2"
   LPUSH mylist "item3"
   
   # 查看列表
   LRANGE mylist 0 -1
   
   # 弹出元素
   LPOP mylist
   ```

3. 哈希操作
   ```bash
   # 设置哈希字段
   HSET user:1 name "John"
   HSET user:1 age 30
   HSET user:1 email "john@example.com"
   
   # 获取哈希字段
   HGET user:1 name
   HGETALL user:1
   ```

4. 集合操作
   ```bash
   # 添加元素
   SADD myset "a" "b" "c"
   
   # 查看集合
   SMEMBERS myset
   
   # 检查元素是否存在
   SISMEMBER myset "a"
   ```

5. 有序集合操作
   ```bash
   # 添加元素
   ZADD myzset 1 "a" 2 "b" 3 "c"
   
   # 查看有序集合
   ZRANGE myzset 0 -1
   
   # 按分数范围查询
   ZRANGEBYSCORE myzset 1 2
   ```

## 实验 3：Redis 性能测试

### 实验步骤
1. 使用 redis-benchmark 测试性能
   ```bash
   # 测试 100000 次 SET 操作
   redis-benchmark -t set -n 100000
   
   # 测试 100000 次 GET 操作
   redis-benchmark -t get -n 100000
   
   # 测试所有命令
   redis-benchmark -n 100000
   ```

2. 观察性能输出
   - 关注每秒操作数（ops/sec）
   - 关注平均响应时间

## 实验 4：Redis 信息查看

### 实验步骤
1. 查看 Redis 服务器信息
   ```bash
   redis-cli
   INFO
   ```

2. 查看内存使用情况
   ```bash
   INFO memory
   ```

3. 查看客户端连接
   ```bash
   INFO clients
   ```

4. 查看命令统计
   ```bash
   INFO commandstats
   ```

## 实验 5：单线程模型验证

### 实验步骤
1. 执行一个耗时操作
   ```bash
   # 在一个终端中执行
   redis-cli
   DEBUG SLEEP 5
   ```

2. 在另一个终端中尝试执行命令
   ```bash
   # 同时在另一个终端中执行
   redis-cli
   PING
   ```

3. 观察现象：第二个命令会等待第一个命令执行完成后才执行，验证 Redis 的单线程模型

## 实验总结
- 成功搭建了 Redis 环境
- 熟悉了 Redis 基本命令
- 验证了 Redis 的单线程模型
- 测试了 Redis 的性能表现

## 后续学习
- 深入了解 Redis 数据结构的底层实现
- 学习 Redis 的核心机制
