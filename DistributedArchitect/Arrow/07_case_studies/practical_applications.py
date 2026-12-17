import pyarrow as pa
import pyarrow.parquet as pq
import pyarrow.compute as pc
import numpy as np
import pandas as pd
import time
import os

print("=== 案例实战与最佳实践 ===")

# 1. 实时数据分析管道
print("\n1. 实时数据分析管道:")

# 模拟 Kafka 数据流
print("模拟 Kafka 数据流处理:")

# 生成模拟数据
def generate_stream_data(batch_size=1000):
    for i in range(10):  # 模拟10个批次
        data = {
            'timestamp': pd.date_range(start='2023-01-01', periods=batch_size, freq='s'),
            'user_id': np.random.randint(1, 1000, size=batch_size),
            'event_type': np.random.choice(['click', 'view', 'purchase'], size=batch_size),
            'value': np.random.uniform(10, 100, size=batch_size)
        }
        yield pa.table(data)

# 流式处理
output_dir = 'stream_output'
os.makedirs(output_dir, exist_ok=True)

batch_count = 0
for batch in generate_stream_data():
    batch_count += 1
    # 处理数据（这里只是简单的聚合）
    agg = batch.group_by('event_type').aggregate([('value', 'sum'), ('user_id', 'count')])
    
    # 写入 Parquet 文件（按时间分区）
    timestamp = pd.Timestamp.now().strftime('%Y%m%d_%H%M%S')
    file_path = os.path.join(output_dir, f' batch_{batch_count}_{timestamp}.parquet')
    pq.write_table(batch, file_path)
    
    print(f"处理批次 {batch_count}, 聚合结果: {agg.to_pydict()}")

# 2. 机器学习特征工程加速
print("\n2. 机器学习特征工程加速:")

# 生成训练数据
print("生成机器学习训练数据:")
n_samples = 100000
n_features = 50

train_data = {
    'id': range(n_samples),
    **{f'feature_{i}': np.random.randn(n_samples) for i in range(n_features)},
    'label': np.random.randint(0, 2, size=n_samples)
}

train_table = pa.table(train_data)

# 写入 Arrow 文件（替代 HDF5/TFRecord）
arrow_file = 'train_data.arrow'
with pa.OSFile(arrow_file, 'wb') as f:
    with pa.RecordBatchStreamWriter(f, train_table.schema) as writer:
        writer.write_table(train_table)

print(f"训练数据写入完成: {arrow_file}")
print(f"文件大小: {os.path.getsize(arrow_file)/(1024*1024):.2f} MB")

# 读取 Arrow 文件作为训练数据
print("\n读取 Arrow 文件作为训练数据:")
start_time = time.time()
with pa.OSFile(arrow_file, 'rb') as f:
    with pa.RecordBatchStreamReader(f) as reader:
        loaded_table = reader.read_all()
load_time = time.time() - start_time

print(f"读取时间: {load_time:.2f} 秒")
print(f"数据形状: {len(loaded_table)} 行, {len(loaded_table.columns)} 列")

# 特征工程示例
print("\n特征工程示例:")
# 使用 Arrow 计算内核进行特征变换
features = [f'feature_{i}' for i in range(n_features)]
for feature in features[:5]:  # 只处理前5个特征作为示例
    # 标准化特征
    mean = pc.mean(loaded_table[feature]).as_py()
    std = pc.stddev(loaded_table[feature]).as_py()
    loaded_table = loaded_table.append_column(
        f'{feature}_scaled',
        pc.divide(pc.subtract(loaded_table[feature], mean), std)
    )

print(f"特征工程完成，新增 {5} 个标准化特征")

# 3. 科学计算与地理信息
print("\n3. 科学计算与地理信息:")

# 生成多维数组数据
print("生成多维数组数据:")
tensor_data = np.random.rand(100, 100, 100)  # 3D 张量

# 将张量转换为 Arrow 格式
tensor_array = pa.array(tensor_data.flatten())
tensor_table = pa.table({
    'tensor': tensor_array,
    'shape': pa.array([tensor_data.shape for _ in range(len(tensor_array))])
})

# 写入 Parquet
tensor_file = 'tensor_data.parquet'
pq.write_table(tensor_table, tensor_file)
print(f"张量数据写入完成: {tensor_file}")

# 4. 金融时序数据处理
print("\n4. 金融时序数据处理:")

# 生成金融时序数据
print("生成金融时序数据:")

# 生成日期范围
dates = pd.date_range(start='2023-01-01', end='2023-12-31', freq='H')
n_records = len(dates)

# 生成多个股票的价格数据
symbols = ['AAPL', 'MSFT', 'GOOGL', 'AMZN', 'META']
financial_data = []

for symbol in symbols:
    # 生成模拟价格数据
    base_price = np.random.uniform(100, 1000)
    prices = base_price * (1 + np.random.randn(n_records) * 0.01).cumsum()
    volumes = np.random.randint(100000, 1000000, size=n_records)
    
    # 创建数据
    for i, (date, price, volume) in enumerate(zip(dates, prices, volumes)):
        financial_data.append({
            'timestamp': date,
            'symbol': symbol,
            'price': price,
            'volume': volume
        })

# 转换为 Arrow Table（先转换为 Pandas DataFrame）
import pandas as pd
financial_df = pd.DataFrame(financial_data)
financial_table = pa.table(financial_df)

# 按时间和股票代码分区写入
print("按时间和股票代码分区写入:")

# 直接写入单个 Parquet 文件（不使用分区，以便演示过滤）
pq.write_table(financial_table, 'financial_data.parquet')

print("金融数据写入完成")

# 读取特定股票的数据
print("\n读取特定股票的数据:")
aapl_data = pq.read_table('financial_data.parquet', filters=[('symbol', '=', 'AAPL')])
print(f"AAPL 数据行数: {len(aapl_data)}")
print(f"AAPL 数据示例: {aapl_data.slice(0, 5).to_pydict()}")

# 5. 最佳实践总结
print("\n5. 最佳实践总结:")
print("1. 使用列式存储（Parquet）减少存储空间和读取时间")
print("2. 利用 Arrow 零拷贝特性加速数据处理")
print("3. 合理设置 Parquet 行组大小（64-256MB）")
print("4. 使用列投影和谓词下推优化读取性能")
print("5. 对于大型数据集，使用流式处理减少内存占用")
print("6. 与现代数据框架（Pandas 2.0+, Polars, DuckDB）集成")
print("7. 在机器学习场景中使用 Arrow 作为数据交换格式")
print("8. 合理设计分区策略以提高查询性能")

# 清理临时文件
import shutil
shutil.rmtree('stream_output', ignore_errors=True)
os.remove('financial_data.parquet')
os.remove(arrow_file)
os.remove(tensor_file)

print("\n清理临时文件完成")
