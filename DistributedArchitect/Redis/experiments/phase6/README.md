# 第六阶段：综合应用实验

## 实验目标
- 整合前面所学的所有知识
- 设计并实现一个完整的 Redis 应用项目
- 应用 Redis 最佳实践
- 解决实际应用中的问题

## 实验 1：设计高可用 Redis 架构

### 实验步骤
1. 架构设计
   - 设计一个高可用的 Redis 架构
   - 包括主从复制、哨兵机制和集群模式
   - 考虑数据分片、负载均衡和故障转移

2. 搭建主从复制架构
   ```bash
   # 启动主服务器
   redis-server --port 6379
   
   # 启动从服务器
   redis-server --port 6380 --slaveof 127.0.0.1 6379
   redis-server --port 6381 --slaveof 127.0.0.1 6379
   
   # 验证复制状态
   redis-cli -p 6379 INFO replication
   redis-cli -p 6380 INFO replication
   redis-cli -p 6381 INFO replication
   ```

3. 配置哨兵机制
   ```bash
   # 创建哨兵配置文件
   cat > sentinel.conf << EOF
   port 26379
   sentinel monitor mymaster 127.0.0.1 6379 2
   sentinel down-after-milliseconds mymaster 5000
   sentinel failover-timeout mymaster 10000
   sentinel parallel-syncs mymaster 1
   EOF
   
   # 启动哨兵
   redis-sentinel sentinel.conf
   
   # 测试故障转移
   # 停止主服务器
   # 观察哨兵选举新的主服务器
   ```

4. 搭建 Redis 集群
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
   
   # 测试集群
   redis-cli -c -p 7000
   SET key "value"
   GET key
   CLUSTER INFO
   ```

## 实验 2：实现 Redis 缓存系统

### 实验步骤
1. 设计缓存系统架构
   - 应用层：使用 Python 或 Java 实现
   - 缓存层：Redis
   - 持久层：MySQL 或 MongoDB

2. 实现基本缓存功能
   ```python
   # Redis 缓存系统实现
   import redis
   import mysql.connector
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 连接 MySQL
   db = mysql.connector.connect(
       host="localhost",
       user="root",
       password="password",
       database="test"
   )
   cursor = db.cursor()
   
   # 创建表
   cursor.execute("CREATE TABLE IF NOT EXISTS users (id INT AUTO_INCREMENT PRIMARY KEY, name VARCHAR(255), email VARCHAR(255))")
   db.commit()
   
   # 缓存键前缀
   CACHE_PREFIX = "user:"
   CACHE_TTL = 3600  # 1小时
   
   def get_user(user_id):
       """获取用户信息，优先从缓存获取"""
       # 构建缓存键
       cache_key = f"{CACHE_PREFIX}{user_id}"
       
       # 尝试从缓存获取
       cached_user = r.get(cache_key)
       if cached_user:
           print(f"从缓存获取用户 {user_id}")
           return eval(cached_user.decode())
       
       # 缓存未命中，从数据库获取
       cursor.execute("SELECT id, name, email FROM users WHERE id = %s", (user_id,))
       user = cursor.fetchone()
       
       if user:
           user_dict = {
               "id": user[0],
               "name": user[1],
               "email": user[2]
           }
           # 将用户信息写入缓存
           r.set(cache_key, str(user_dict), ex=CACHE_TTL)
           print(f"从数据库获取用户 {user_id}，并写入缓存")
           return user_dict
       else:
           print(f"用户 {user_id} 不存在")
           return None
   
   def create_user(name, email):
       """创建用户"""
       # 插入数据库
       cursor.execute("INSERT INTO users (name, email) VALUES (%s, %s)", (name, email))
       db.commit()
       user_id = cursor.lastrowid
       
       # 构建用户信息
       user_dict = {
           "id": user_id,
           "name": name,
           "email": email
       }
       
       # 写入缓存
       cache_key = f"{CACHE_PREFIX}{user_id}"
       r.set(cache_key, str(user_dict), ex=CACHE_TTL)
       print(f"创建用户 {user_id}，并写入缓存")
       
       return user_dict
   
   def update_user(user_id, name=None, email=None):
       """更新用户信息"""
       # 构建更新语句
       update_fields = []
       update_values = []
       
       if name:
           update_fields.append("name = %s")
           update_values.append(name)
       if email:
           update_fields.append("email = %s")
           update_values.append(email)
       
       if not update_fields:
           print("没有要更新的字段")
           return get_user(user_id)
       
       # 执行更新
       update_query = f"UPDATE users SET {', '.join(update_fields)} WHERE id = %s"
       update_values.append(user_id)
       cursor.execute(update_query, update_values)
       db.commit()
       
       # 更新缓存
       user = get_user(user_id)
       if user:
           if name:
               user["name"] = name
           if email:
               user["email"] = email
           
           cache_key = f"{CACHE_PREFIX}{user_id}"
           r.set(cache_key, str(user), ex=CACHE_TTL)
           print(f"更新用户 {user_id}，并更新缓存")
       
       return user
   
   def delete_user(user_id):
       """删除用户"""
       # 从数据库删除
       cursor.execute("DELETE FROM users WHERE id = %s", (user_id,))
       db.commit()
       
       # 从缓存删除
       cache_key = f"{CACHE_PREFIX}{user_id}"
       r.delete(cache_key)
       print(f"删除用户 {user_id}，并从缓存删除")
   
   # 测试
   print("=== 测试缓存系统 ===")
   
   # 创建用户
   user1 = create_user("John Doe", "john@example.com")
   print(f"创建用户: {user1}")
   
   # 从缓存获取用户
   user1_from_cache = get_user(user1["id"])
   print(f"从缓存获取用户: {user1_from_cache}")
   
   # 更新用户
   updated_user = update_user(user1["id"], name="John Smith")
   print(f"更新用户: {updated_user}")
   
   # 再次从缓存获取用户
   user1_updated = get_user(user1["id"])
   print(f"从缓存获取更新后的用户: {user1_updated}")
   
   # 删除用户
   delete_user(user1["id"])
   
   # 尝试获取已删除的用户
   deleted_user = get_user(user1["id"])
   print(f"尝试获取已删除的用户: {deleted_user}")
   
   # 关闭连接
   cursor.close()
   db.close()
   ```

3. 实现缓存高级特性
   - 缓存预热
   - 缓存刷新
   - 缓存监控

4. 性能测试
   ```bash
   # 测试缓存系统性能
   python -m timeit -n 1000 "get_user(1)"
   ```

## 实验 3：Redis 消息队列应用

### 实验步骤
1. 设计消息队列系统
   - 使用 Redis 的列表实现简单的消息队列
   - 支持生产者-消费者模式
   - 实现消息的发布和订阅

2. 实现消息队列
   ```python
   # Redis 消息队列实现
   import redis
   import threading
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 队列名称
   QUEUE_NAME = "task_queue"
   
   def producer():
       """生产者：生成消息"""
       for i in range(10):
           message = f"Task {i}"
           # 将消息推入队列
           r.lpush(QUEUE_NAME, message)
           print(f"生产者: 发送消息 '{message}'")
           time.sleep(0.5)
   
   def consumer(consumer_id):
       """消费者：处理消息"""
       while True:
           # 从队列尾部获取消息（阻塞方式）
           message = r.brpop(QUEUE_NAME, timeout=1)
           if message:
               task = message[1].decode()
               print(f"消费者 {consumer_id}: 处理消息 '{task}'")
               # 模拟处理时间
               time.sleep(1)
           else:
               # 队列为空，退出
               break
   
   # 测试消息队列
   print("=== 测试消息队列 ===")
   
   # 启动生产者线程
   producer_thread = threading.Thread(target=producer)
   producer_thread.start()
   
   # 启动两个消费者线程
   consumer_threads = []
   for i in range(2):
       t = threading.Thread(target=consumer, args=(i,))
       consumer_threads.append(t)
       t.start()
   
   # 等待生产者完成
   producer_thread.join()
   
   # 等待消费者处理完所有消息
   for t in consumer_threads:
       t.join()
   
   print("=== 消息队列测试完成 ===")
   ```

3. 实现发布/订阅模式
   ```python
   # Redis 发布/订阅实现
   import redis
   import threading
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 频道名称
   CHANNEL_NAME = "news"
   
   def publisher():
       """发布者：发布消息"""
       for i in range(5):
           message = f"News {i}: Breaking news!"
           # 发布消息
           r.publish(CHANNEL_NAME, message)
           print(f"发布者: 发布消息 '{message}'")
           time.sleep(1)
   
   def subscriber(subscriber_id):
       """订阅者：接收消息"""
       # 创建订阅对象
       pubsub = r.pubsub()
       # 订阅频道
       pubsub.subscribe(CHANNEL_NAME)
       
       # 接收消息
       for message in pubsub.listen():
           if message['type'] == 'message':
               print(f"订阅者 {subscriber_id}: 接收消息 '{message['data'].decode()}'")
           # 当发布者完成后，退出订阅
           if message['data'].decode() == "News 4: Breaking news!":
               pubsub.unsubscribe()
               break
   
   # 测试发布/订阅
   print("=== 测试发布/订阅 ===")
   
   # 启动订阅者线程
   subscriber_threads = []
   for i in range(3):
       t = threading.Thread(target=subscriber, args=(i,))
       subscriber_threads.append(t)
       t.start()
   
   # 等待订阅者准备就绪
   time.sleep(0.5)
   
   # 启动发布者线程
   publisher_thread = threading.Thread(target=publisher)
   publisher_thread.start()
   
   # 等待所有线程完成
   publisher_thread.join()
   for t in subscriber_threads:
       t.join()
   
   print("=== 发布/订阅测试完成 ===")
   ```

## 实验 4：Redis 会话管理

### 实验步骤
1. 设计会话管理系统
   - 使用 Redis 存储会话数据
   - 实现会话的创建、更新、查询和销毁
   - 支持会话过期和自动清理

2. 实现会话管理
   ```python
   # Redis 会话管理实现
   import redis
   import uuid
   import time
   
   # 连接 Redis
   r = redis.Redis(host='localhost', port=6379, db=0)
   
   # 会话键前缀
   SESSION_PREFIX = "session:"
   SESSION_TTL = 3600  # 1小时
   
   def create_session(user_id):
       """创建会话"""
       # 生成会话 ID
       session_id = str(uuid.uuid4())
       # 构建会话键
       session_key = f"{SESSION_PREFIX}{session_id}"
       # 会话数据
       session_data = {
           "user_id": user_id,
           "created_at": int(time.time()),
           "last_accessed": int(time.time())
       }
       # 存储会话数据
       r.hset(session_key, mapping=session_data)
       # 设置过期时间
       r.expire(session_key, SESSION_TTL)
       print(f"创建会话: {session_id}  for user {user_id}")
       return session_id
   
   def get_session(session_id):
       """获取会话"""
       session_key = f"{SESSION_PREFIX}{session_id}"
       # 从 Redis 获取会话数据
       session_data = r.hgetall(session_key)
       if session_data:
           # 更新最后访问时间
           r.hset(session_key, "last_accessed", int(time.time()))
           # 刷新过期时间
           r.expire(session_key, SESSION_TTL)
           # 转换数据类型
           session = {k.decode(): v.decode() for k, v in session_data.items()}
           session["user_id"] = int(session["user_id"])
           session["created_at"] = int(session["created_at"])
           session["last_accessed"] = int(session["last_accessed"])
           print(f"获取会话: {session_id} for user {session['user_id']}")
           return session
       else:
           print(f"会话不存在: {session_id}")
           return None
   
   def update_session(session_id, **kwargs):
       """更新会话"""
       session_key = f"{SESSION_PREFIX}{session_id}"
       # 检查会话是否存在
       if r.exists(session_key):
           # 更新会话数据
           for key, value in kwargs.items():
               r.hset(session_key, key, value)
           # 更新最后访问时间
           r.hset(session_key, "last_accessed", int(time.time()))
           # 刷新过期时间
           r.expire(session_key, SESSION_TTL)
           print(f"更新会话: {session_id} with {kwargs}")
           return True
       else:
           print(f"会话不存在: {session_id}")
           return False
   
   def delete_session(session_id):
       """删除会话"""
       session_key = f"{SESSION_PREFIX}{session_id}"
       # 删除会话
       deleted = r.delete(session_key)
       if deleted:
           print(f"删除会话: {session_id}")
           return True
       else:
           print(f"会话不存在: {session_id}")
           return False
   
   def get_user_sessions(user_id):
       """获取用户的所有会话"""
       # 查找所有会话键
       session_keys = r.keys(f"{SESSION_PREFIX}*")
       user_sessions = []
       
       for key in session_keys:
           # 获取会话数据
           session_data = r.hgetall(key)
           if session_data:
               session_user_id = int(session_data[b"user_id"].decode())
               if session_user_id == user_id:
                   session_id = key.decode().replace(SESSION_PREFIX, "")
                   user_sessions.append(session_id)
       
       print(f"用户 {user_id} 的会话: {user_sessions}")
       return user_sessions
   
   # 测试会话管理
   print("=== 测试会话管理 ===")
   
   # 创建会话
   session1 = create_session(1)
   session2 = create_session(1)
   session3 = create_session(2)
   
   # 获取会话
   get_session(session1)
   get_session(session2)
   get_session(session3)
   
   # 更新会话
   update_session(session1, username="john")
   get_session(session1)
   
   # 获取用户的所有会话
   get_user_sessions(1)
   get_user_sessions(2)
   
   # 删除会话
   delete_session(session1)
   get_session(session1)
   
   # 再次获取用户的所有会话
   get_user_sessions(1)
   
   print("=== 会话管理测试完成 ===")
   ```

## 实验 5：综合项目实践

### 实验步骤
1. 设计一个完整的 Redis 应用项目
   - 项目名称：Redis 缓存与消息队列系统
   - 功能：
     - 用户管理（注册、登录、登出）
     - 商品管理（添加、查询、更新）
     - 订单管理（创建、查询、处理）
     - 消息通知（实时通知、异步处理）

2. 项目架构
   - 前端：React 或 Vue
   - 后端：Flask 或 Express
   - 缓存：Redis
   - 数据库：MySQL 或 MongoDB

3. 实现核心功能
   - 用户认证与会话管理
   - 商品缓存
   - 订单处理与消息队列
   - 实时通知

4. 部署与测试
   - 部署到本地环境
   - 进行功能测试
   - 进行性能测试

## 实验总结
- 整合了前面所学的所有知识
- 设计并实现了一个完整的 Redis 应用项目
- 应用了 Redis 最佳实践
- 解决了实际应用中的问题

## 后续学习
- 学习 Redis 6.0+ 的新特性
- 研究 Redis 在大规模分布式系统中的应用
- 探索 Redis 与其他技术的集成
