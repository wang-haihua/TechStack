import pyarrow as pa
import pyarrow.compute as pc
import numpy as np

print("=== Arrow 内存计算深度实践 ===")

# 1. 复杂数据结构构建
print("\n1. 复杂数据结构构建:")

# 创建嵌套类型数据
struct_array = pa.array([
    {"name": "Alice", "age": 25},
    {"name": "Bob", "age": 30},
    {"name": "Charlie", "age": 35}
])

list_array = pa.array([[1, 2, 3], [4, 5], [6, 7, 8, 9]])

print(f"结构体数组: {struct_array}")
print(f"列表数组: {list_array}")

# 2. 计算内核使用
print("\n2. 计算内核使用:")

# 创建测试数据
int_array = pa.array([1, 2, 3, 4, 5])
float_array = pa.array([1.1, 2.2, 3.3, 4.4, 5.5])
string_array = pa.array(["apple", "banana", "cherry", "date", "elderberry"])

# 算术运算
print("\n算术运算:")
result = pc.add(int_array, 10)
print(f"int_array + 10: {result}")

result = pc.multiply(float_array, 2)
print(f"float_array * 2: {result}")

# 比较运算
print("\n比较运算:")
result = pc.greater(int_array, 3)
print(f"int_array > 3: {result}")

# 字符串操作
print("\n字符串操作:")
result = pc.utf8_lower(string_array)
print(f"字符串小写: {result}")

result = pc.utf8_length(string_array)
print(f"字符串长度: {result}")

# 聚合操作
print("\n聚合操作:")
result = pc.sum(int_array)
print(f"总和: {result}")

result = pc.mean(float_array)
print(f"平均值: {result}")

result = pc.min(int_array)
print(f"最小值: {result}")

result = pc.max(int_array)
print(f"最大值: {result}")

# 3. RecordBatch 与 Table 操作
print("\n3. RecordBatch 与 Table 操作:")

# 创建 Table
table = pa.table({
    "id": [1, 2, 3, 4, 5],
    "name": ["Alice", "Bob", "Charlie", "David", "Eve"],
    "score": [85, 90, 78, 92, 88]
})

print(f"原始表: {table.to_pydict()}")

# 列选择
print("\n列选择:")
selected_table = table.select(["id", "score"])
print(f"选择 id 和 score 列: {selected_table.to_pydict()}")

# 过滤
print("\n过滤:")
filtered_table = table.filter(pc.greater(table["score"], 85))
print(f"score > 85 的行: {filtered_table.to_pydict()}")

# 排序
print("\n排序:")
sorted_table = table.sort_by([("score", "descending")])
print(f"按 score 降序排序: {sorted_table.to_pydict()}")

# 4. 内存池管理
print("\n4. 内存池管理:")

# 获取默认内存池
memory_pool = pa.default_memory_pool()
print(f"默认内存池: {memory_pool}")
print(f"当前使用内存: {memory_pool.bytes_allocated()} 字节")

# 创建大型数组
large_array = pa.array(np.random.rand(1000000))
print(f"创建大型数组后内存使用: {memory_pool.bytes_allocated()} 字节")

# 释放内存（通过Python的垃圾回收）
del large_array
import gc
gc.collect()
print(f"释放内存后使用: {memory_pool.bytes_allocated()} 字节")
