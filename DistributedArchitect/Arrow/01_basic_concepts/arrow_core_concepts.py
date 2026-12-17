import pyarrow as pa
import pyarrow.parquet as pq
import numpy as np

# 1. 演示 Arrow 列式内存格式
print("=== Arrow 核心概念演示 ===")

# 创建 Arrow 数组
int_array = pa.array([1, 2, 3, 4, 5])
string_array = pa.array(["a", "b", "c", "d", "e"])
float_array = pa.array([1.1, 2.2, 3.3, 4.4, 5.5])

print("\n1. Arrow 数组创建:")
print(f"整数数组: {int_array}")
print(f"字符串数组: {string_array}")
print(f"浮点数数组: {float_array}")

# 创建 Schema
print("\n2. Schema 定义:")
schema = pa.schema([
    ("id", pa.int64()),
    ("name", pa.string()),
    ("value", pa.float64())
])
print(f"Schema: {schema}")

# 创建 RecordBatch
print("\n3. RecordBatch 创建:")
record_batch = pa.RecordBatch.from_arrays(
    [int_array, string_array, float_array],
    names=["id", "name", "value"]
)
print(f"RecordBatch: {record_batch}")
print(f"RecordBatch 行数: {len(record_batch)}")

# 创建 Table
print("\n4. Table 创建:")
table = pa.Table.from_batches([record_batch])
print(f"Table: {table}")
print(f"Table 列数: {len(table.columns)}")

# 内存使用情况
print("\n5. 内存使用情况:")
print(f"Table 内存大小: {table.nbytes} 字节")

# 零拷贝特性演示
print("\n6. 零拷贝特性演示:")
sliced_table = table.slice(1, 3)  # 从第2行开始，取3行
print(f"原始表: {table.to_pydict()}")
print(f"切片表: {sliced_table.to_pydict()}")

# 序列化与反序列化
print("\n7. 序列化与反序列化:")
# 使用 Table 的 serialize 方法
import io
output = io.BytesIO()
with pa.ipc.RecordBatchStreamWriter(output, table.schema) as writer:
    writer.write_table(table)
output.seek(0)
with pa.ipc.RecordBatchStreamReader(output) as reader:
    deserialized_table = reader.read_all()
print(f"反序列化后表: {deserialized_table.to_pydict()}")
