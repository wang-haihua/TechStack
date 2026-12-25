#ifndef MR_H
#define MR_H

#include <chrono>
#include <rpc/msgpack.hpp>
#include <rpc/msgpack/adaptor/define.hpp>

#include <string>
#include <vector>

struct KeyValue {
  std::string key;
  std::string value;
};

enum class TaskType {
  kMap,
  kReduce,
  kWait,
  kExit,
};

MSGPACK_ADD_ENUM(TaskType)

enum class TaskStatus {
  kIdle,
  kAssigned,
  kFinished,
};

MSGPACK_ADD_ENUM(TaskStatus)

struct Task {
  int taskId = -1;
  TaskType type = TaskType::kWait;
  std::vector<std::string> inputPaths;
  TaskStatus status = TaskStatus::kIdle;
  int nMap = 0;
  int nReduce = 0;
  std::chrono::steady_clock::time_point assignTime;
  int attempt = 0;
  std::string workerId;

  MSGPACK_DEFINE(taskId, type, inputPaths, status, nMap, nReduce, attempt);
};

// 定义函数指针类型 MapFunction 和 ReduceFunction
// 和 extern C 配置实现：插件侧到处稳定 C 符号名，宿主侧使用 dlsym
// 那地址并转换成统一的回调类型
using MapFunction = std::vector<KeyValue> (*)(std::string filename,
                                              std::string contents);
using ReduceFunction = std::string (*)(std::string key,
                                       std::vector<std::string> values);

#endif