import pyarrow as pa
import pyarrow.parquet as pq
import numpy as np
import time
import os

print("=== Parquet 工程化实践 ===")

# 1. 生成测试数据
print("\n1. 生成测试数据:")
n_rows = 1000000
n_cols = 10

data = {}
for i in range(n_cols):
    if i % 2 == 0:
        # 整数列
        data[f'col_{i}'] = np.random.randint(0, 1000, size=n_rows)
    else:
        # 浮点数列
        data[f'col_{i}'] = np.random.randn(n_rows)

# 字符串列
data['string_col'] = np.array([f'str_{i}' for i in range(n_rows)], dtype='U')

table = pa.table(data)
print(f"生成 {n_rows} 行 {len(data)} 列的数据")

# 2. 写入策略与性能调优
print("\n2. 写入策略与性能调优:")

# 不同行组大小的对比
row_group_sizes = [64 * 1024 * 1024, 128 * 1024 * 1024, 256 * 1024 * 1024]
compression_codecs = ['snappy', 'gzip', 'zstd']

for row_group_size in row_group_sizes:
    for compression in compression_codecs:
        filename = f'parquet_test_{row_group_size//(1024*1024)}mb_{compression}.parquet'
        
        start_time = time.time()
        pq.write_table(
            table,
            filename,
            row_group_size=row_group_size,
            compression=compression
        )
        write_time = time.time() - start_time
        file_size = os.path.getsize(filename)
        
        print(f"行组大小: {row_group_size//(1024*1024)}MB, 压缩: {compression}")
        print(f"  写入时间: {write_time:.2f} 秒")
        print(f"  文件大小: {file_size/(1024*1024):.2f} MB")
        
        # 读取性能测试
        start_time = time.time()
        read_table = pq.read_table(filename)
        read_time = time.time() - start_time
        print(f"  读取时间: {read_time:.2f} 秒")
        
        os.remove(filename)

# 3. 列投影与谓词下推
print("\n3. 列投影与谓词下推:")

# 写入测试文件
test_file = 'test_predicate.parquet'
pq.write_table(table, test_file, compression='snappy')

# 全表读取
start_time = time.time()
full_table = pq.read_table(test_file)
full_read_time = time.time() - start_time
print(f"全表读取时间: {full_read_time:.2f} 秒")

# 列投影（只读取部分列）
start_time = time.time()
projected_table = pq.read_table(test_file, columns=['col_0', 'col_1', 'string_col'])
projected_read_time = time.time() - start_time
print(f"列投影读取时间: {projected_read_time:.2f} 秒")
print(f"性能提升: {full_read_time / projected_read_time:.2f}x")

# 谓词下推
start_time = time.time()
filtered_table = pq.read_table(
    test_file,
    filters=[('col_0', '>', 500)]
)
filtered_read_time = time.time() - start_time
print(f"谓词下推读取时间: {filtered_read_time:.2f} 秒")
print(f"过滤后行数: {len(filtered_table)}")

# 组合列投影和谓词下推
start_time = time.time()
combined_table = pq.read_table(
    test_file,
    columns=['col_0', 'string_col'],
    filters=[('col_0', '>', 500)]
)
combined_read_time = time.time() - start_time
print(f"组合优化读取时间: {combined_read_time:.2f} 秒")

# 4. 复杂数据类型处理
print("\n4. 复杂数据类型处理:")

# 创建包含嵌套类型的表
nested_data = {
    'id': [1, 2, 3],
    'name': ['Alice', 'Bob', 'Charlie'],
    'address': [
        {'street': '123 Main St', 'city': 'New York', 'zip': 10001},
        {'street': '456 Oak Ave', 'city': 'Los Angeles', 'zip': 90210},
        {'street': '789 Pine Rd', 'city': 'Chicago', 'zip': 60601}
    ],
    'hobbies': [
        ['reading', 'hiking', 'coding'],
        ['swimming', 'cooking'],
        ['gaming', 'traveling', 'photography']
    ]
}

nested_table = pa.table(nested_data)
nested_file = 'nested_data.parquet'
pq.write_table(nested_table, nested_file)

# 读取嵌套数据
read_nested = pq.read_table(nested_file)
print(f"嵌套数据 schema: {read_nested.schema}")
print(f"嵌套数据: {read_nested.to_pydict()}")

# 清理临时文件
os.remove(test_file)
os.remove(nested_file)
print("\n清理临时文件完成")
