# Apache Arrow + Parquet 从入门到精通：实践代码

本项目提供了完整的 Apache Arrow + Parquet 实践代码，按照教程提纲的结构组织，涵盖从入门到精通的所有内容。

## 项目结构

```
arrow-learning/
├── requirements.txt              # 依赖配置文件
├── 01_basic_concepts/           # 第一部分：基础认知篇
│   └── arrow_core_concepts.py    # Arrow 核心概念演示
├── 02_quick_start/              # 第二部分：环境搭建与快速上手
│   └── csv_to_parquet.py         # 从 CSV 到 Parquet 的完整流转
├── 03_arrow_memory/             # 第三部分：Arrow 内存计算深度实践
│   └── arrow_compute.py          # Arrow 计算内核与数据结构操作
├── 04_parquet_engineering/      # 第四部分：Parquet 工程化实践
│   └── parquet_optimization.py   # Parquet 性能调优与读取优化
├── 05_integration/              # 第五部分：Arrow + Parquet 整合实战
│   └── framework_integration.py  # 与主流框架的集成
├── 06_advanced_topics/          # 第六部分：高级主题与生产部署
│   └── advanced_features.py      # 高级特性与生产部署
└── 07_case_studies/             # 第七部分：案例实战与最佳实践
    └── practical_applications.py # 实际应用场景
```

## 环境配置

1. 安装依赖：

```bash
pip install -r requirements.txt
```

2. 依赖版本：
   - pyarrow==15.0.0
   - pandas==2.1.0
   - numpy==1.24.0
   - matplotlib==3.7.0
   - polars==0.19.0
   - duckdb==0.8.1

## 运行示例

### 1. 基础认知篇

```bash
python 01_basic_concepts/arrow_core_concepts.py
```

演示 Arrow 核心概念，包括列式内存格式、Schema、RecordBatch、Table 等。

### 2. 快速上手

```bash
python 02_quick_start/csv_to_parquet.py
```

演示从 CSV 到 Parquet 的完整流转，对比 PyArrow 与 Pandas 的性能差异。

### 3. Arrow 内存计算深度实践

```bash
python 03_arrow_memory/arrow_compute.py
```

演示 Arrow 计算内核的使用，包括复杂数据结构构建、向量化计算、内存池管理等。

### 4. Parquet 工程化实践

```bash
python 04_parquet_engineering/parquet_optimization.py
```

演示 Parquet 的写入策略、性能调优、列投影与谓词下推等优化技术。

### 5. 框架集成

```bash
python 05_integration/framework_integration.py
```

演示与 Pandas、Polars、DuckDB 等主流框架的集成，以及流式处理和 Schema 演化。

### 6. 高级主题

```bash
python 06_advanced_topics/advanced_features.py
```

演示内存管理、自定义扩展类型、Parquet 加密、Arrow Flight 协议等高级特性。

### 7. 案例实战

```bash
python 07_case_studies/practical_applications.py
```

演示实时数据分析管道、机器学习特征工程加速、科学计算与地理信息、金融时序数据处理等实际应用场景。

## 学习路径

### 入门阶段（1-2周）
- 理解列式存储优势
- 完成基础读写操作
- 重点：基础认知篇、快速上手、整合实战（流式处理）

### 进阶阶段（3-4周）
- 掌握性能调优技巧
- 完成与主流框架的集成
- 重点：Arrow 内存计算、Parquet 工程化、框架集成

### 精通阶段（2-3月）
- 具备二次开发能力
- 设计企业级架构
- 重点：高级主题、案例实战、源码阅读

## 注意事项

1. 代码中的临时文件会在运行完成后自动清理
2. 部分高级特性（如 Parquet 加密、Arrow Flight）需要额外的依赖支持
3. 建议在 Python 3.8+ 环境下运行
4. 大型数据处理可能需要较多内存，请根据实际情况调整数据规模

## 参考资源

- [Apache Arrow 官方文档](https://arrow.apache.org/docs/)
- [Apache Parquet 官方文档](https://parquet.apache.org/documentation/)
- [PyArrow 文档](https://arrow.apache.org/docs/python/)

本项目代码涵盖了从内存布局原理到分布式架构设计的完整知识图谱，强调 Arrow 作为内存计算标准与 Parquet 作为存储标准的协同优势，适合构建高性能数据分析基础设施的工程师与架构师。
