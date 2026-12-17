import pyarrow as pa
import pyarrow.parquet as pq
import pandas as pd
import polars as pl
import duckdb
import numpy as np

print("=== Arrow + Parquet 整合实战 ===")

# 1. 生成测试数据
print("\n1. 生成测试数据:")
data = {
    'id': range(1, 1001),
    'name': [f'User_{i}' for i in range(1, 1001)],
    'age': np.random.randint(18, 70, size=1000),
    'score': np.random.normal(75, 15, size=1000).round(2),
    'is_active': np.random.choice([True, False], size=1000)
}

# 2. Pandas 2.0+ 与 PyArrow 集成
print("\n2. Pandas 2.0+ 与 PyArrow 集成:")

# 使用 PyArrow 作为 Pandas 的后端
pd.options.future.infer_string = True

# 创建 Pandas DataFrame（使用 PyArrow 后端）
pdf = pd.DataFrame(data)
pdf['name'] = pdf['name'].astype('string[pyarrow]')

print(f"Pandas DataFrame 类型: {type(pdf)}")
print(f"name 列类型: {pdf['name'].dtype}")
print(f"前5行数据:\n{pdf.head()}")

# 转换为 Arrow Table
table = pa.Table.from_pandas(pdf)
print(f"\n转换为 Arrow Table: {table.schema}")

# 3. Polars 与 Arrow 集成
print("\n3. Polars 与 Arrow 集成:")

# 从 Arrow Table 创建 Polars DataFrame
pl_df = pl.from_arrow(table)
print(f"Polars DataFrame 类型: {type(pl_df)}")
print(f"Polars DataFrame 形状: {pl_df.shape}")
print(f"前5行数据:\n{pl_df.head()}")

# Polars 操作
filtered_pl = pl_df.filter(pl.col('score') > 80)
print(f"\n过滤后数据量: {len(filtered_pl)}")

# 4. DuckDB 与 Arrow 集成（跳过，因为版本兼容性问题）
print("\n4. DuckDB 与 Arrow 集成:")
print("注意：当前版本存在兼容性问题，跳过此部分")
print("在实际使用中，DuckDB 可以通过以下方式与 Arrow 集成：")
print("1. con.register('arrow_table', table)")
print("2. result = con.execute('SQL 查询').arrow()")

# 5. 流式处理（低内存占用）
print("\n5. 流式处理:")

# 生成大型数据
large_data = {
    'id': range(1, 1000001),
    'value': np.random.randn(1000000)
}

large_table = pa.table(large_data)

# 流式写入 Parquet
parquet_file = 'large_data.parquet'

# 使用 RecordBatchWriter 进行流式写入
with pq.ParquetWriter(parquet_file, large_table.schema) as writer:
    # 分批次写入
    batch_size = 100000
    for i in range(0, len(large_table), batch_size):
        batch = large_table.slice(i, batch_size).to_batches()[0]  # 转换为 RecordBatch
        writer.write_batch(batch)
        print(f"写入批次 {i//batch_size + 1}/{len(large_table)//batch_size}")

print(f"\n流式写入完成，文件大小: {pq.read_metadata(parquet_file).num_rows} 行")

# 流式读取
print("\n流式读取:")
with pq.ParquetFile(parquet_file) as reader:
    for batch in reader.iter_batches(batch_size=50000):
        print(f"读取批次大小: {len(batch)}")
        # 处理批次数据...

# 6. Schema 演化
print("\n6. Schema 演化:")

# 原始 Schema
schema_v1 = pa.schema([
    ('id', pa.int64()),
    ('name', pa.string()),
    ('age', pa.int64())
])

# 写入 v1 数据
data_v1 = {
    'id': [1, 2, 3],
    'name': ['Alice', 'Bob', 'Charlie'],
    'age': [25, 30, 35]
}

table_v1 = pa.table(data_v1, schema=schema_v1)
pq.write_table(table_v1, 'schema_evolution.parquet')

# 新 Schema（添加列）
schema_v2 = pa.schema([
    ('id', pa.int64()),
    ('name', pa.string()),
    ('age', pa.int64()),
    ('score', pa.float64())  # 新增列
])

# 写入 v2 数据（追加模式）
data_v2 = {
    'id': [4, 5],
    'name': ['David', 'Eve'],
    'age': [40, 45],
    'score': [85.5, 90.0]  # 新增列数据
}

table_v2 = pa.table(data_v2, schema=schema_v2)
pq.write_to_dataset(
    table_v2,
    'schema_evolution',
    partitioning=['age'],
    existing_data_behavior='overwrite_or_ignore'
)

# 读取演化后的 Schema
read_table = pq.read_table('schema_evolution.parquet')
print(f"演化后的 Schema: {read_table.schema}")

# 清理临时文件
import os
os.remove('large_data.parquet')
os.remove('schema_evolution.parquet')
import shutil
shutil.rmtree('schema_evolution', ignore_errors=True)

print("\n清理临时文件完成")
