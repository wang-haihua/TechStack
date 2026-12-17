# 第四阶段：源码深度分析实验

## 实验目标
- 深入理解 Redis 核心模块的实现
- 分析 Redis 服务器的工作原理
- 理解 Redis 高级特性的实现
- 掌握源码阅读的方法和技巧

## 实验 1：核心模块源码精读

### 实验步骤
1. 准备 Redis 源码
   ```bash
   # 克隆 Redis 源码
   git clone https://github.com/redis/redis.git
   cd redis
   git checkout 7.0
   ```

2. 阅读 networking.c 源码
   ```bash
   # 查看 networking.c 文件
   cat src/networking.c
   
   # 分析客户端连接处理逻辑
   grep -n "acceptTcpHandler" src/networking.c
   grep -n "readQueryFromClient" src/networking.c
   grep -n "sendReplyToClient" src/networking.c
   ```

3. 阅读 server.c 源码
   ```bash
   # 查看 server.c 文件
   cat src/server.c
   
   # 分析服务器初始化和主循环
   grep -n "main" src/server.c
   grep -n "serverCron" src/server.c
   ```

4. 阅读命令实现
   ```bash
   # 查看 GET 命令实现
   grep -n "getCommand" src/object.c
   
   # 查看 SET 命令实现
   grep -n "setCommand" src/object.c
   ```

5. 分析源码结构
   - 理解 Redis 源码的目录结构
   - 掌握核心模块的职责划分
   - 分析模块间的调用关系

## 实验 2：服务器初始化与主循环

### 实验步骤
1. 跟踪服务器初始化过程
   ```bash
   # 查看服务器初始化函数
   grep -n "initServer" src/server.c
   
   # 分析初始化步骤
   # 1. 初始化服务器状态
   # 2. 加载配置文件
   # 3. 初始化数据结构
   # 4. 打开监听端口
   # 5. 初始化事件循环
   # 6. 加载持久化文件
   # 7. 启动服务器进程
   ```

2. 分析主循环
   ```bash
   # 查看主循环
   grep -n "aeMain" src/ae.c
   
   # 分析事件循环的执行
   # 1. 处理文件事件（客户端请求）
   # 2. 处理时间事件（定时任务）
   # 3. 循环执行
   ```

3. 模拟服务器初始化
   ```python
   # 简单的服务器初始化模拟
   class Server:
       def __init__(self):
           self.config = {}
           self.clients = []
           self.db = {}
           self.event_loop = None
       
       def init_config(self):
           print("初始化配置")
           self.config = {
               "port": 6379,
               "bind": "127.0.0.1",
               "maxmemory": "1GB",
               "maxmemory-policy": "allkeys-lru"
           }
       
       def init_db(self):
           print("初始化数据库")
           self.db = {}
           for i in range(16):
               self.db[i] = {}
       
       def init_event_loop(self):
           print("初始化事件循环")
           # 这里可以集成前面实现的 EventLoop
           self.event_loop = "EventLoop instance"
       
       def load_persistence(self):
           print("加载持久化文件")
           # 模拟加载 RDB 或 AOF 文件
       
       def start(self):
           print("启动服务器")
           print(f"监听端口: {self.config['port']}")
           print("服务器运行中...")
   
   # 测试服务器初始化
   server = Server()
   server.init_config()
   server.init_db()
   server.init_event_loop()
   server.load_persistence()
   server.start()
   ```

## 实验 3：命令执行流程

### 实验步骤
1. 分析命令执行流程
   ```bash
   # 查看命令执行入口
   grep -n "processCommand" src/server.c
   
   # 分析命令执行步骤
   # 1. 解析命令
   # 2. 查找命令实现
   # 3. 执行命令
   # 4. 发送响应
   ```

2. 跟踪 GET 命令执行
   ```bash
   # 查看 GET 命令实现
   grep -A 20 "getCommand" src/object.c
   ```

3. 跟踪 SET 命令执行
   ```bash
   # 查看 SET 命令实现
   grep -A 30 "setCommand" src/object.c
   ```

4. 模拟命令执行流程
   ```python
   # 简单的命令执行流程模拟
   class Command:
       def __init__(self, name, handler):
           self.name = name
           self.handler = handler
   
   class RedisServer:
       def __init__(self):
           self.db = {}
           self.commands = {}
           self.register_commands()
       
       def register_commands(self):
           self.commands["GET"] = Command("GET", self.get_command)
           self.commands["SET"] = Command("SET", self.set_command)
           self.commands["DEL"] = Command("DEL", self.del_command)
       
       def get_command(self, args):
           if len(args) != 1:
               return "-ERR wrong number of arguments for 'GET' command\r\n"
           key = args[0]
           if key in self.db:
               return f"+{self.db[key]}\r\n"
           else:
               return "$-1\r\n"
       
       def set_command(self, args):
           if len(args) != 2:
               return "-ERR wrong number of arguments for 'SET' command\r\n"
           key, value = args[0], args[1]
           self.db[key] = value
           return "+OK\r\n"
       
       def del_command(self, args):
           if len(args) < 1:
               return "-ERR wrong number of arguments for 'DEL' command\r\n"
           deleted = 0
           for key in args:
               if key in self.db:
                   del self.db[key]
                   deleted += 1
           return f":{deleted}\r\n"
       
       def process_command(self, cmd_line):
           parts = cmd_line.strip().split()
           if not parts:
               return "-ERR empty command\r\n"
           
           cmd_name = parts[0].upper()
           if cmd_name not in self.commands:
               return f"-ERR unknown command '{cmd_name}'\r\n"
           
           cmd = self.commands[cmd_name]
           return cmd.handler(parts[1:])
   
   # 测试命令执行
   server = RedisServer()
   
   print("执行 SET 命令:")
   print(server.process_command("SET name Redis"))
   
   print("执行 GET 命令:")
   print(server.process_command("GET name"))
   
   print("执行 DEL 命令:")
   print(server.process_command("DEL name"))
   
   print("执行 GET 命令:")
   print(server.process_command("GET name"))
   ```

## 实验 4：主从复制实现

### 实验步骤
1. 查看主从复制源码
   ```bash
   # 查看 replication.c 文件
   cat src/replication.c
   
   # 分析主从复制初始化
   grep -n "replicationCron" src/replication.c
   
   # 分析全量同步
   grep -n "syncCommand" src/replication.c
   
   # 分析部分同步
   grep -n "psyncCommand" src/replication.c
   ```

2. 配置主从复制
   ```bash
   # 启动主服务器
   redis-server --port 6379
   
   # 启动从服务器
   redis-server --port 6380 --slaveof 127.0.0.1 6379
   
   # 验证复制状态
   redis-cli -p 6379 INFO replication
   redis-cli -p 6380 INFO replication
   ```

3. 测试主从复制
   ```bash
   # 在主服务器上写入数据
   redis-cli -p 6379 SET key "value"
   
   # 在从服务器上读取数据
   redis-cli -p 6380 GET key
   
   # 测试故障转移
   # 停止主服务器
   # 手动将从服务器提升为主服务器
   redis-cli -p 6380 SLAVEOF NO ONE
   ```

## 实验 5：集群实现

### 实验步骤
1. 查看集群源码
   ```bash
   # 查看 cluster.c 文件
   cat src/cluster.c
   
   # 分析集群初始化
   grep -n "clusterInit" src/cluster.c
   
   # 分析哈希槽分配
   grep -n "clusterLoadSlotsConfigFromServer" src/cluster.c
   ```

2. 配置 Redis 集群
   ```bash
   # 创建 6 个 Redis 实例（3 主 3 从）
   for port in 7000 7001 7002 7003 7004 7005; do
       mkdir -p /tmp/redis-cluster/$port
       cp redis.conf /tmp/redis-cluster/$port/
       sed -i "s/port 6379/port $port/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/protected-mode yes/protected-mode no/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/daemonize no/daemonize yes/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/pidfile \/var\/run\/redis_6379.pid/pidfile \/tmp\/redis-cluster\/$port\/redis_$port.pid/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/logfile \"\"/logfile \/tmp\/redis-cluster\/$port\/redis_$port.log/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/dir \.\//dir \/tmp\/redis-cluster\/$port\//g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/# cluster-enabled yes/cluster-enabled yes/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/# cluster-config-file nodes-6379.conf/cluster-config-file nodes-$port.conf/g" /tmp/redis-cluster/$port/redis.conf
       sed -i "s/# cluster-node-timeout 15000/cluster-node-timeout 15000/g" /tmp/redis-cluster/$port/redis.conf
       redis-server /tmp/redis-cluster/$port/redis.conf
   done
   
   # 创建集群
   redis-cli --cluster create 127.0.0.1:7000 127.0.0.1:7001 127.0.0.1:7002 127.0.0.1:7003 127.0.0.1:7004 127.0.0.1:7005 --cluster-replicas 1
   ```

3. 测试集群
   ```bash
   # 连接集群
   redis-cli -c -p 7000
   
   # 写入数据
   SET key "value"
   
   # 读取数据
   GET key
   
   # 查看集群信息
   CLUSTER INFO
   CLUSTER NODES
   ```

## 实验总结
- 深入理解了 Redis 核心模块的实现
- 分析了 Redis 服务器的工作原理
- 理解了 Redis 高级特性的实现
- 掌握了源码阅读的方法和技巧

## 后续学习
- 学习 Redis 性能优化
- 掌握 Redis 实战应用
