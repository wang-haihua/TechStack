# 第五阶段：实战应用层实验

## 实验目标
- 掌握 Redis 性能优化的方法
- 学习 Redis 监控和排查技巧
- 理解缓存设计模式
- 解决 Redis 实战中的常见问题

## 实验 1：性能优化

### 实验步骤
1. 配置优化
   ```bash
   # 编辑 Redis 配置文件
   sudo vim /etc/redis/redis.conf
   
   # 优化内存配置
   maxmemory 2GB
   maxmemory-policy allkeys-lru
   
   # 优化持久化配置
   appendonly yes
   appendfsync everysec
   
   # 优化网络配置
   tcp-keepalive 60
   timeout 0
   
   # 优化客户端配置
   maxclients 10000
   ```

2. 测试优化效果
   ```bash
   # 重启 Redis 服务
   sudo systemctl restart redis
   
   # 测试优化前性能
   redis-benchmark -t set,get -n 100000 -q
   
   # 应用优化配置后测试性能
   redis-benchmark -t set,get -n 100000 -q
   ```

3. 内存优化
   ```bash
   # 查看内存使用情况
   redis-cli INFO memory
   
   # 查找大键
   redis-cli --bigkeys
   
   # 查找热键
   redis-cli --hotkeys
   
   # 优化内存使用
   # 1. 合理设置过期时间
   # 2. 优化数据结构
   # 3. 使用压缩列表
   # 4. 避免大键
   ```

4. 命令优化
   ```bash
   # 优化命令使用
   # 1. 使用批量命令
   redis-cli MSET key1 value1 key2 value2 key3 value3
   redis-cli MGET key1 key2 key3
   
   # 2. 避免使用 O(N) 命令
   # 避免使用 KEYS *
   # 使用 SCAN 代替 KEYS
   redis-cli SCAN 0 MATCH key*
   
   # 3. 合理使用管道
   echo -e "SET key1 value1\nGET key1\nSET key2 value2\nGET key2" | redis-cli --pipe
   ```

## 实验 2：监控与排查

### 实验步骤
1. 使用 Redis 内置监控
   ```bash
   # 查看服务器信息
   redis-cli INFO
   
   # 查看内存使用情况
   redis-cli INFO memory
   
   # 查看客户端连接
   redis-cli INFO clients
   
   # 查看命令统计
   redis-cli INFO commandstats
   
   # 查看持久化信息
   redis-cli INFO persistence
   
   # 查看复制信息
   redis-cli INFO replication
   ```

2. 使用 Redis 监控工具
   ```bash
   # 安装 redis-stat
   gem install redis-stat
   
   # 启动监控
   redis-stat
   
   # 安装 redis-top
   git clone https://github.com/andymccurdy/redis-top.git
   cd redis-top
   python redis-top.py
   ```

3. 使用 Prometheus + Grafana 监控
   ```bash
   # 安装 Prometheus
   wget https://github.com/prometheus/prometheus/releases/download/v2.30.0/prometheus-2.30.0.linux-amd64.tar.gz
   tar -xzf prometheus-2.30.0.linux-amd64.tar.gz
   cd prometheus-2.30.0.linux-amd64
   
   # 安装 Redis  exporter
   wget https://github.com/oliver006/redis_exporter/releases/download/v1.29.0/redis_exporter-v1.29.0.linux-amd64.tar.gz
   tar -xzf redis_exporter-v1.29.0.linux-amd64.tar.gz
   cd redis_exporter-v1.29.0.linux-amd64
   ./redis_exporter
   
   # 配置 Prometheus
   # 编辑 prometheus.yml
   # 添加 Redis  exporter 目标
   
   # 启动 Prometheus
   ./prometheus
   
   # 安装 Grafana
   wget https://dl.grafana.com/oss/release/grafana-8.2.0.linux-amd64.tar.gz
   tar -xzf grafana-8.2.0.linux-amd64.tar.gz
   cd grafana-8.2.0
   ./bin/grafana-server
   ```

4. 问题排查
   ```bash
   # 排查内存问题
   redis-cli INFO memory
   redis-cli --bigkeys
   
   # 排查连接问题
   redis-cli INFO clients
   netstat -an | grep 6379
   
   # 排查持久化问题
   redis-cli INFO persistence
   ls -lh /var/lib/redis/
   
   # 排查复制问题
   redis-cli INFO replication
   ```

## 实验 3：缓存设计模式

### 实验步骤
1. Cache Aside 模式
   ```python
   # Cache Aside 模式实现
   import redis
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 模拟数据库
   db = {}
   
   def get_data(key):
       # 先从缓存获取
       value = r.get(key)
       if value:
           print(f"从缓存获取数据: {key} = {value.decode()}")
           return value.decode()
       
       # 缓存未命中，从数据库获取
       value = db.get(key)
       if value:
           print(f"从数据库获取数据: {key} = {value}")
           # 将数据写入缓存
           r.set(key, value, ex=3600)  # 设置过期时间
       else:
           print(f"数据不存在: {key}")
       
       return value
   
   def set_data(key, value):
       # 更新数据库
       db[key] = value
       print(f"更新数据库: {key} = {value}")
       
       # 更新缓存
       r.set(key, value, ex=3600)
       print(f"更新缓存: {key} = {value}")
   
   # 测试
   set_data("user:1", "John")
   get_data("user:1")  # 从缓存获取
   get_data("user:1")  # 从缓存获取
   
   set_data("user:1", "John Doe")
   get_data("user:1")  # 从缓存获取新值
   ```

2. Read/Write Through 模式
   ```python
   # Read/Write Through 模式实现
   import redis
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 模拟数据库
   db = {}
   
   def read_through(key):
       # 先从缓存获取
       value = r.get(key)
       if value:
           print(f"从缓存获取数据: {key} = {value.decode()}")
           return value.decode()
       
       # 缓存未命中，从数据库获取
       value = db.get(key)
       if value:
           print(f"从数据库获取数据: {key} = {value}")
           # 将数据写入缓存
           r.set(key, value, ex=3600)
       else:
           print(f"数据不存在: {key}")
       
       return value
   
   def write_through(key, value):
       # 更新缓存
       r.set(key, value, ex=3600)
       print(f"更新缓存: {key} = {value}")
       
       # 更新数据库
       db[key] = value
       print(f"更新数据库: {key} = {value}")
   
   # 测试
   write_through("user:2", "Alice")
   read_through("user:2")  # 从缓存获取
   read_through("user:2")  # 从缓存获取
   
   write_through("user:2", "Alice Smith")
   read_through("user:2")  # 从缓存获取新值
   ```

3. Write Behind 模式
   ```python
   # Write Behind 模式实现
   import redis
   import threading
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 模拟数据库
   db = {}
   
   # 待同步的操作队列
   sync_queue = []
   sync_lock = threading.Lock()
   
   def write_behind(key, value):
       # 更新缓存
       r.set(key, value, ex=3600)
       print(f"更新缓存: {key} = {value}")
       
       # 将操作加入同步队列
       with sync_lock:
           sync_queue.append((key, value))
   
   def sync_to_db():
       while True:
           if sync_queue:
               with sync_lock:
                   key, value = sync_queue.pop(0)
               # 更新数据库
               db[key] = value
               print(f"同步到数据库: {key} = {value}")
           time.sleep(1)  # 每秒同步一次
   
   # 启动同步线程
   sync_thread = threading.Thread(target=sync_to_db, daemon=True)
   sync_thread.start()
   
   # 测试
   write_behind("user:3", "Bob")
   write_behind("user:4", "Charlie")
   
   # 读取数据
   print(f"从缓存读取 user:3: {r.get('user:3').decode()}")
   print(f"从缓存读取 user:4: {r.get('user:4').decode()}")
   
   # 等待同步完成
   time.sleep(2)
   print(f"从数据库读取 user:3: {db.get('user:3')}")
   print(f"从数据库读取 user:4: {db.get('user:4')}")
   ```

## 实验 4：缓存问题解决方案

### 实验步骤
1. 缓存穿透解决方案
   ```python
   # 缓存穿透解决方案
   import redis
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 模拟数据库
   db = {"user:1": "John", "user:2": "Alice"}
   
   def get_data_with_bloom_filter(key):
       # 简单的布隆过滤器模拟
       bloom_filter = {"user:1", "user:2"}  # 实际应用中使用真正的布隆过滤器
       
       # 先检查布隆过滤器
       if key not in bloom_filter:
           print(f"布隆过滤器拦截: {key}")
           return None
       
       # 从缓存获取
       value = r.get(key)
       if value:
           print(f"从缓存获取数据: {key} = {value.decode()}")
           return value.decode()
       
       # 缓存未命中，从数据库获取
       value = db.get(key)
       if value:
           print(f"从数据库获取数据: {key} = {value}")
           # 将数据写入缓存
           r.set(key, value, ex=3600)
       else:
           print(f"数据不存在: {key}")
           # 设置空值缓存，防止缓存穿透
           r.set(key, "", ex=60)  # 空值缓存时间较短
       
       return value
   
   # 测试
   print("测试存在的数据:")
   get_data_with_bloom_filter("user:1")
   get_data_with_bloom_filter("user:1")  # 从缓存获取
   
   print("\n测试不存在的数据:")
   get_data_with_bloom_filter("user:999")  # 布隆过滤器拦截
   get_data_with_bloom_filter("user:999")  # 布隆过滤器拦截
   ```

2. 缓存击穿解决方案
   ```python
   # 缓存击穿解决方案
   import redis
   import time
   import threading
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 模拟数据库
   db = {"hot_key": "hot_value"}
   
   # 锁
   lock = threading.Lock()
   
   def get_hot_data(key):
       # 从缓存获取
       value = r.get(key)
       if value:
           print(f"从缓存获取热点数据: {key} = {value.decode()}")
           return value.decode()
       
       # 缓存未命中，使用锁防止缓存击穿
       with lock:
           # 再次检查缓存，防止其他线程已经更新了缓存
           value = r.get(key)
           if value:
               print(f"从缓存获取热点数据: {key} = {value.decode()}")
               return value.decode()
           
           # 从数据库获取
           value = db.get(key)
           if value:
               print(f"从数据库获取热点数据: {key} = {value}")
               # 将数据写入缓存，设置较长的过期时间
               r.set(key, value, ex=3600)
           else:
               print(f"数据不存在: {key}")
       
       return value
   
   # 模拟多个线程同时访问热点数据
   def test_cache_breakdown():
       threads = []
       for i in range(10):
           t = threading.Thread(target=get_hot_data, args=("hot_key",))
           threads.append(t)
           t.start()
       
       for t in threads:
           t.join()
   
   # 测试
   # 先删除缓存
   r.delete("hot_key")
   print("测试缓存击穿:")
   test_cache_breakdown()
   ```

3. 缓存雪崩解决方案
   ```python
   # 缓存雪崩解决方案
   import redis
   import time
   import random
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 模拟数据库
   db = {}
   for i in range(100):
       db[f"key:{i}"] = f"value:{i}"
   
   def set_data_with_random_ttl(key, value):
       # 设置随机过期时间，防止缓存雪崩
       ttl = 3600 + random.randint(0, 1800)  # 1-1.5小时
       r.set(key, value, ex=ttl)
       print(f"设置数据: {key} = {value}, ttl={ttl}")
   
   def get_data(key):
       # 从缓存获取
       value = r.get(key)
       if value:
           print(f"从缓存获取数据: {key} = {value.decode()}")
           return value.decode()
       
       # 缓存未命中，从数据库获取
       value = db.get(key)
       if value:
           print(f"从数据库获取数据: {key} = {value}")
           # 将数据写入缓存，设置随机过期时间
           set_data_with_random_ttl(key, value)
       else:
           print(f"数据不存在: {key}")
       
       return value
   
   # 测试
   print("设置数据（带随机过期时间）:")
   for i in range(10):
       set_data_with_random_ttl(f"key:{i}", db[f"key:{i}"])
   
   print("\n获取数据:")
   for i in range(10):
       get_data(f"key:{i}")
   ```

## 实验 5：大 Key 和热 Key 解决方案

### 实验步骤
1. 大 Key 解决方案
   ```bash
   # 查找大 Key
   redis-cli --bigkeys
   
   # 拆分大 Key
   # 1. 哈希拆分
   # 将大哈希拆分为多个小哈希
   HSET user:1:basic name "John"
   HSET user:1:basic age 30
   HSET user:1:address city "New York"
   HSET user:1:address zip "10001"
   
   # 2. 列表拆分
   # 将大列表拆分为多个小列表
   LPUSH user:1:posts:1 "post1"
   LPUSH user:1:posts:1 "post2"
   LPUSH user:1:posts:2 "post3"
   LPUSH user:1:posts:2 "post4"
   
   # 3. 集合拆分
   # 将大集合拆分为多个小集合
   SADD user:1:tags:1 "tag1"
   SADD user:1:tags:1 "tag2"
   SADD user:1:tags:2 "tag3"
   SADD user:1:tags:2 "tag4"
   ```

2. 热 Key 解决方案
   ```bash
   # 查找热 Key
   redis-cli --hotkeys
   
   # 热 Key 解决方案
   # 1. 本地缓存
   # 在应用端使用本地缓存（如 Guava Cache）缓存热 Key
   
   # 2. Redis 集群
   # 将热 Key 分布到多个 Redis 实例
   
   # 3. 读写分离
   # 热 Key 读操作使用从节点，写操作使用主节点
   ```

## 实验总结
- 掌握了 Redis 性能优化的方法
- 学习了 Redis 监控和排查技巧
- 理解了缓存设计模式
- 掌握了 Redis 实战中的常见问题解决方案

## 后续学习
- 设计高可用的 Redis 架构
- 学习 Redis 在微服务架构中的应用
