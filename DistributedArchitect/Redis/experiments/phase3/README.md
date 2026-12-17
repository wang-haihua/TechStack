# 第三阶段：核心机制层实验

## 实验目标
- 理解 Redis 事件循环和 IO 多路复用机制
- 掌握 Redis 持久化原理（RDB 和 AOF）
- 理解 Redis 内存管理和淘汰策略
- 验证核心机制的工作原理

## 实验 1：事件循环与 IO 多路复用

### 实验步骤
1. 查看事件循环源码
   ```bash
   # 查看 ae.c 源码
   cat /path/to/redis/src/ae.c
   ```

2. 分析事件循环机制
   - 理解文件事件和时间事件的处理
   - 分析 IO 多路复用的封装
   - 理解事件循环的执行流程

3. 实践：观察事件循环的工作
   ```bash
   # 启动 Redis 并查看事件循环信息
   redis-cli
   INFO eventloop
   ```

4. 模拟事件循环
   ```python
   import select
   import socket
   import time
   
   # 简单的事件循环实现
   class EventLoop:
       def __init__(self):
           self.running = False
           self.read_fds = {}
           self.write_fds = {}
       
       def add_read_handler(self, fd, handler):
           self.read_fds[fd] = handler
       
       def add_write_handler(self, fd, handler):
           self.write_fds[fd] = handler
       
       def remove_read_handler(self, fd):
           if fd in self.read_fds:
               del self.read_fds[fd]
       
       def remove_write_handler(self, fd):
           if fd in self.write_fds:
               del self.write_fds[fd]
       
       def run(self):
           self.running = True
           while self.running:
               # 获取所有文件描述符
               rlist = list(self.read_fds.keys())
               wlist = list(self.write_fds.keys())
               
               if not rlist and not wlist:
                   time.sleep(0.1)
                   continue
               
               # 使用 select 进行 IO 多路复用
               rready, wready, _ = select.select(rlist, wlist, [], 0.1)
               
               # 处理可读事件
               for fd in rready:
                   if fd in self.read_fds:
                       self.read_fds[fd]()
               
               # 处理可写事件
               for fd in wready:
                   if fd in self.write_fds:
                       self.write_fds[fd]()
       
       def stop(self):
           self.running = False
   
   # 测试事件循环
   def test_event_loop():
       loop = EventLoop()
       
       # 创建一个服务器套接字
       server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
       server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
       server.bind(('localhost', 8888))
       server.listen(5)
       server.setblocking(False)
       
       def accept_handler():
           client, addr = server.accept()
           print(f"Accepted connection from {addr}")
           client.setblocking(False)
           
           def read_handler():
               data = client.recv(1024)
               if data:
                   print(f"Received: {data.decode()}")
                   # 注册写事件
                   loop.add_write_handler(client.fileno(), write_handler)
               else:
                   print(f"Connection closed by {addr}")
                   loop.remove_read_handler(client.fileno())
                   client.close()
           
           def write_handler():
               client.send(b"Hello from event loop!")
               loop.remove_write_handler(client.fileno())
           
           loop.add_read_handler(client.fileno(), read_handler)
       
       loop.add_read_handler(server.fileno(), accept_handler)
       
       print("Event loop started. Listening on port 8888...")
       try:
           loop.run()
       except KeyboardInterrupt:
           loop.stop()
           server.close()
           print("Event loop stopped.")
   
   if __name__ == "__main__":
       test_event_loop()
   ```

## 实验 2：RDB 持久化

### 实验步骤
1. 配置 RDB 持久化
   ```bash
   # 编辑 Redis 配置文件
   sudo vim /etc/redis/redis.conf
   
   # 配置 RDB 持久化
   save 900 1    # 900秒内至少1个键被修改
   save 300 10   # 300秒内至少10个键被修改
   save 60 10000 # 60秒内至少10000个键被修改
   ```

2. 手动触发 RDB 持久化
   ```bash
   redis-cli
   SAVE       # 同步持久化
   BGSAVE     # 异步持久化
   ```

3. 观察 RDB 文件
   ```bash
   # 查看 RDB 文件位置
   redis-cli CONFIG GET dir
   
   # 查看 RDB 文件
   ls -la /var/lib/redis/
   ```

4. 测试 RDB 恢复
   ```bash
   # 停止 Redis
   sudo systemctl stop redis
   
   # 备份 RDB 文件
   sudo cp /var/lib/redis/dump.rdb /var/lib/redis/dump.rdb.bak
   
   # 启动 Redis
   sudo systemctl start redis
   
   # 写入一些数据
   redis-cli
   SET key1 "value1"
   SET key2 "value2"
   BGSAVE
   
   # 停止 Redis
   sudo systemctl stop redis
   
   # 恢复 RDB 文件
   sudo cp /var/lib/redis/dump.rdb.bak /var/lib/redis/dump.rdb
   
   # 启动 Redis
   sudo systemctl start redis
   
   # 验证数据
   redis-cli
   GET key1
   GET key2
   ```

## 实验 3：AOF 持久化

### 实验步骤
1. 配置 AOF 持久化
   ```bash
   # 编辑 Redis 配置文件
   sudo vim /etc/redis/redis.conf
   
   # 启用 AOF
   appendonly yes
   
   # 配置 AOF 同步策略
   appendfsync everysec  # 每秒同步
   # appendfsync always  # 每次写入都同步
   # appendfsync no      # 由操作系统决定
   ```

2. 观察 AOF 文件
   ```bash
   # 查看 AOF 文件位置
   redis-cli CONFIG GET dir
   
   # 查看 AOF 文件
   ls -la /var/lib/redis/
   
   # 查看 AOF 文件内容
   cat /var/lib/redis/appendonly.aof
   ```

3. 测试 AOF 重写
   ```bash
   redis-cli
   # 写入大量数据
   for i in {1..1000}; do SET key$i "value$i"; done
   
   # 查看 AOF 文件大小
   ls -lh /var/lib/redis/appendonly.aof
   
   # 手动触发 AOF 重写
   BGREWRITEAOF
   
   # 再次查看 AOF 文件大小
   ls -lh /var/lib/redis/appendonly.aof
   ```

4. 测试 AOF 恢复
   ```bash
   # 停止 Redis
   sudo systemctl stop redis
   
   # 备份 AOF 文件
   sudo cp /var/lib/redis/appendonly.aof /var/lib/redis/appendonly.aof.bak
   
   # 启动 Redis
   sudo systemctl start redis
   
   # 写入一些数据
   redis-cli
   SET key1 "value1"
   SET key2 "value2"
   
   # 停止 Redis
   sudo systemctl stop redis
   
   # 恢复 AOF 文件
   sudo cp /var/lib/redis/appendonly.aof.bak /var/lib/redis/appendonly.aof
   
   # 启动 Redis
   sudo systemctl start redis
   
   # 验证数据
   redis-cli
   GET key1
   GET key2
   ```

## 实验 4：内存淘汰策略

### 实验步骤
1. 配置内存限制和淘汰策略
   ```bash
   # 编辑 Redis 配置文件
   sudo vim /etc/redis/redis.conf
   
   # 设置内存限制（例如 100MB）
   maxmemory 100mb
   
   # 设置淘汰策略
   maxmemory-policy allkeys-lru  # 对所有键使用 LRU 算法
   # maxmemory-policy volatile-lru  # 只对设置了过期时间的键使用 LRU 算法
   # maxmemory-policy allkeys-random  # 随机淘汰所有键
   # maxmemory-policy volatile-random  # 随机淘汰设置了过期时间的键
   # maxmemory-policy volatile-ttl  # 淘汰过期时间最近的键
   # maxmemory-policy noeviction  # 不淘汰，拒绝写入
   ```

2. 测试内存淘汰
   ```bash
   redis-cli
   
   # 查看内存使用情况
   INFO memory
   
   # 写入大量数据
   for i in {1..10000}; do SET key$i "value$i"; done
   
   # 再次查看内存使用情况
   INFO memory
   
   # 继续写入数据，观察淘汰情况
   for i in {10001..20000}; do SET key$i "value$i"; done
   
   # 查看内存使用情况
   INFO memory
   
   # 检查是否有键被淘汰
   GET key1
   GET key10000
   GET key15000
   ```

3. 测试 LRU vs LFU
   ```bash
   # 配置为 LRU 策略
   redis-cli CONFIG SET maxmemory-policy allkeys-lru
   
   # 写入数据
   for i in {1..1000}; do SET key$i "value$i"; done
   
   # 访问部分键
   for i in {1..100}; do GET key$i; done
   
   # 写入更多数据，观察淘汰
   for i in {1001..2000}; do SET key$i "value$i"; done
   
   # 检查访问过的键是否保留
   GET key1
   GET key100
   GET key900
   
   # 配置为 LFU 策略
   redis-cli CONFIG SET maxmemory-policy allkeys-lfu
   
   # 重置数据
   FLUSHALL
   
   # 写入数据
   for i in {1..1000}; do SET key$i "value$i"; done
   
   # 多次访问部分键
   for j in {1..10}; do for i in {1..100}; do GET key$i; done; done
   
   # 写入更多数据，观察淘汰
   for i in {1001..2000}; do SET key$i "value$i"; done
   
   # 检查频繁访问的键是否保留
   GET key1
   GET key100
   GET key900
   ```

## 实验 5：过期键删除策略

### 实验步骤
1. 测试惰性删除
   ```bash
   redis-cli
   
   # 设置带过期时间的键
   SET key1 "value1" EX 5
   SET key2 "value2" EX 10
   
   # 立即访问，应该存在
   GET key1
   GET key2
   
   # 等待 6 秒
   sleep 6
   
   # 访问 key1，应该返回 nil（已被惰性删除）
   GET key1
   
   # 访问 key2，应该仍然存在
   GET key2
   ```

2. 测试定期删除
   ```bash
   redis-cli
   
   # 设置多个带过期时间的键
   for i in {1..1000}; do SET key$i "value$i" EX 1; done
   
   # 查看键的数量
   DBSIZE
   
   # 等待 2 秒
   sleep 2
   
   # 手动触发定期删除
   redis-cli DEBUG OBJECT key1
   
   # 查看键的数量，应该减少
   DBSIZE
   ```

3. 分析过期键删除策略
   - 惰性删除：访问时检查，优点是节省 CPU，缺点是可能占用内存
   - 定期删除：定时检查，优点是及时释放内存，缺点是可能影响性能
   - Redis 结合使用两种策略，平衡 CPU 和内存使用

## 实验总结
- 理解了 Redis 事件循环和 IO 多路复用机制
- 掌握了 Redis 持久化原理（RDB 和 AOF）
- 理解了 Redis 内存管理和淘汰策略
- 验证了核心机制的工作原理

## 后续学习
- 深入了解 Redis 源码
- 学习 Redis 高级特性
