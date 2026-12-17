# 第二阶段：数据结构层实验

## 实验目标
- 理解 Redis 底层数据结构的实现
- 观察数据编码的转换过程
- 验证数据结构的性能特性
- 模拟实现简单的数据结构

## 实验 1：SDS 实现原理

### 实验步骤
1. 查看 SDS 源码结构
   ```bash
   # 查看 Redis 源码中的 SDS 实现
   grep -r "struct sdshdr" /path/to/redis/src
   ```

2. 分析 SDS 与 C 字符串的区别
   - 长度计算：SDS 直接存储长度，C 字符串需要遍历
   - 缓冲区溢出：SDS 有空间预分配，C 字符串没有
   - 二进制安全：SDS 可以存储任意二进制数据

3. 实践：使用 Redis 字符串命令
   ```bash
   redis-cli
   
   # 设置字符串
   SET mystring "Hello Redis"
   
   # 获取字符串长度
   STRLEN mystring
   
   # 追加字符串
   APPEND mystring "!"
   GET mystring
   STRLEN mystring
   ```

## 实验 2：列表实现（quicklist）

### 实验步骤
1. 观察列表编码转换
   ```bash
   redis-cli
   
   # 创建一个空列表
   LPUSH mylist "a"
   LPUSH mylist "b"
   LPUSH mylist "c"
   
   # 查看编码（应该是 ziplist）
   DEBUG OBJECT mylist
   
   # 插入大量元素
   LPUSH mylist $(seq 1 10000)
   
   # 再次查看编码（应该是 quicklist）
   DEBUG OBJECT mylist
   ```

2. 分析 quicklist 的设计
   - quicklist 是双向链表和压缩列表的结合
   - 每个节点是一个压缩列表
   - 平衡了内存使用和访问性能

3. 测试列表操作性能
   ```bash
   # 测试 LPUSH 性能
   redis-benchmark -t lpush -n 100000
   
   # 测试 LRANGE 性能
   redis-benchmark -t lrange -n 100000
   ```

## 实验 3：哈希表实现（dict）

### 实验步骤
1. 观察哈希表编码转换
   ```bash
   redis-cli
   
   # 创建一个小哈希表
   HSET myhash field1 "value1"
   HSET myhash field2 "value2"
   
   # 查看编码（应该是 ziplist）
   DEBUG OBJECT myhash
   
   # 插入大量字段
   for i in {1..1000}; do redis-cli HSET myhash field$i "value$i"; done
   
   # 再次查看编码（应该是 hashtable）
   DEBUG OBJECT myhash
   ```

2. 理解渐进式 rehash
   - 查看 dict.c 源码中的 rehash 实现
   - 理解为什么 Redis 使用渐进式 rehash
   - 观察 rehash 过程

3. 测试哈希表操作性能
   ```bash
   # 测试 HSET 性能
   redis-benchmark -t hset -n 100000
   
   # 测试 HGET 性能
   redis-benchmark -t hget -n 100000
   ```

## 实验 4：跳表实现（skiplist）

### 实验步骤
1. 观察有序集合编码转换
   ```bash
   redis-cli
   
   # 创建一个小有序集合
   ZADD myzset 1 "a" 2 "b" 3 "c"
   
   # 查看编码（应该是 ziplist）
   DEBUG OBJECT myzset
   
   # 插入大量元素
   for i in {1..1000}; do redis-cli ZADD myzset $i "member$i"; done
   
   # 再次查看编码（应该是 skiplist）
   DEBUG OBJECT myzset
   ```

2. 分析跳表的优势
   - 跳表 vs 红黑树的对比
   - 跳表的查找、插入、删除操作
   - 跳表的空间复杂度

3. 测试有序集合操作性能
   ```bash
   # 测试 ZADD 性能
   redis-benchmark -t zadd -n 100000
   
   # 测试 ZRANGE 性能
   redis-benchmark -t zrange -n 100000
   ```

## 实验 5：集合实现

### 实验步骤
1. 观察集合编码转换
   ```bash
   redis-cli
   
   # 创建一个整数集合
   SADD myset 1 2 3 4 5
   
   # 查看编码（应该是 intset）
   DEBUG OBJECT myset
   
   # 插入一个字符串元素
   SADD myset "string"
   
   # 再次查看编码（应该是 hashtable）
   DEBUG OBJECT myset
   ```

2. 测试集合操作性能
   ```bash
   # 测试 SADD 性能
   redis-benchmark -t sadd -n 100000
   
   # 测试 SMEMBERS 性能
   redis-benchmark -t smembers -n 100000
   ```

## 实验 6：数据结构实现模拟

### 实验步骤
1. 实现简单的 SDS
   ```python
   # sds模拟实现
   class SDS:
       def __init__(self, init_str=""):
           self.buf = init_str.encode()
           self.len = len(self.buf)
           self.free = 0
       
       def append(self, s):
           new_len = self.len + len(s)
           # 空间预分配
           if new_len > len(self.buf):
               new_buf = bytearray(new_len * 2)
               new_buf[:self.len] = self.buf
               self.buf = new_buf
           self.buf[self.len:self.len+len(s)] = s.encode()
           self.len = new_len
           self.free = len(self.buf) - self.len
       
       def __len__(self):
           return self.len
       
       def __str__(self):
           return self.buf[:self.len].decode()
   
   # 测试
   s = SDS("Hello")
   print(f"初始字符串: {s}, 长度: {len(s)}")
   s.append(" Redis")
   print(f"追加后字符串: {s}, 长度: {len(s)}")
   ```

2. 实现简单的跳表
   ```python
   import random
   
   class Node:
       def __init__(self, value, level):
           self.value = value
           self.forward = [None] * (level + 1)
   
   class SkipList:
       def __init__(self, max_level=16):
           self.max_level = max_level
           self.level = 0
           self.header = Node(None, max_level)
       
       def random_level(self):
           level = 0
           while random.random() < 0.5 and level < self.max_level:
               level += 1
           return level
       
       def insert(self, value):
           update = [None] * (self.max_level + 1)
           current = self.header
           
           for i in range(self.level, -1, -1):
               while current.forward[i] and current.forward[i].value < value:
                   current = current.forward[i]
               update[i] = current
           
           new_level = self.random_level()
           if new_level > self.level:
               for i in range(self.level + 1, new_level + 1):
                   update[i] = self.header
               self.level = new_level
           
           new_node = Node(value, new_level)
           for i in range(new_level + 1):
               new_node.forward[i] = update[i].forward[i]
               update[i].forward[i] = new_node
       
       def search(self, value):
           current = self.header
           for i in range(self.level, -1, -1):
               while current.forward[i] and current.forward[i].value < value:
                   current = current.forward[i]
           current = current.forward[0]
           if current and current.value == value:
               return current
           return None
       
       def delete(self, value):
           update = [None] * (self.max_level + 1)
           current = self.header
           
           for i in range(self.level, -1, -1):
               while current.forward[i] and current.forward[i].value < value:
                   current = current.forward[i]
               update[i] = current
           
           current = current.forward[0]
           if current and current.value == value:
               for i in range(self.level + 1):
                   if update[i].forward[i] != current:
                       break
                   update[i].forward[i] = current.forward[i]
               
               while self.level > 0 and not self.header.forward[self.level]:
                   self.level -= 1
       
       def display(self):
           for i in range(self.level, -1, -1):
               print(f"Level {i}: ", end="")
               node = self.header.forward[i]
               while node:
                   print(f"{node.value} ", end="")
                   node = node.forward[i]
               print()
   
   # 测试
   sl = SkipList()
   for i in [3, 6, 7, 9, 12, 19, 17, 26, 21, 25]:
       sl.insert(i)
   
   print("跳表结构:")
   sl.display()
   
   print("\n搜索 19:", sl.search(19) is not None)
   print("搜索 20:", sl.search(20) is not None)
   
   sl.delete(19)
   print("\n删除 19 后的跳表结构:")
   sl.display()
   ```

## 实验总结
- 理解了 Redis 底层数据结构的实现原理
- 观察了数据编码的转换过程
- 验证了不同数据结构的性能特性
- 模拟实现了简单的数据结构

## 后续学习
- 深入了解 Redis 的核心机制
- 学习 Redis 的持久化原理
