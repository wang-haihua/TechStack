import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.csv as csv
import pandas as pd
import time
import os

# 1. 创建示例 CSV 数据
print("=== 从 CSV 到 Parquet 快速上手 ===")

# 创建测试数据
data = {
    'id': [1, 2, 3, 4, 5, 6, 7, 8, 9, 10],
    'name': ['Alice', 'Bob', 'Charlie', 'David', 'Eve', 'Frank', 'Grace', 'Henry', 'Ivy', 'Jack'],
    'age': [25, 30, 35, 40, 45, 50, 55, 60, 65, 70],
    'score': [85.5, 90.0, 78.5, 92.5, 88.0, 95.0, 82.5, 76.0, 89.0, 91.5]
}

# 写入 CSV 文件
csv_file = 'test_data.csv'
pd.DataFrame(data).to_csv(csv_file, index=False)
print(f"创建 CSV 文件: {csv_file}")

# 2. 使用 PyArrow 读取 CSV
print("\n2. 使用 PyArrow 读取 CSV:")
start_time = time.time()
table = csv.read_csv(csv_file)
pyarrow_time = time.time() - start_time
print(f"PyArrow 读取时间: {pyarrow_time:.4f} 秒")
print(f"表结构: {table.schema}")
print(f"数据: {table.to_pydict()}")

# 3. 与 Pandas 对比
print("\n3. 与 Pandas 读取速度对比:")
start_time = time.time()
pdf = pd.read_csv(csv_file)
pandas_time = time.time() - start_time
print(f"Pandas 读取时间: {pandas_time:.4f} 秒")
print(f"PyArrow 速度提升: {pandas_time / pyarrow_time:.2f}x")

# 4. 写入 Parquet 文件
print("\n4. 写入 Parquet 文件:")
parquet_file = 'test_data.parquet'
pq.write_table(table, parquet_file)
print(f"创建 Parquet 文件: {parquet_file}")
print(f"文件大小: {os.path.getsize(parquet_file)} 字节")

# 5. 读取 Parquet 文件
print("\n5. 读取 Parquet 文件:")
read_table = pq.read_table(parquet_file)
print(f"读取的表结构: {read_table.schema}")
print(f"读取的数据: {read_table.to_pydict()}")

# 6. 查看 Parquet 文件元数据
print("\n6. Parquet 文件元数据:")
metadata = pq.read_metadata(parquet_file)
print(f"行数: {metadata.num_rows}")
print(f"列数: {len(metadata.schema)}")
print(f"压缩方式: {metadata.row_group(0).column(0).compression}")

# 清理临时文件
os.remove(csv_file)
os.remove(parquet_file)
print("\n清理临时文件完成")
