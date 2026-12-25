#ifndef MR_H
#define MR_H

#include <rpc/msgpack.hpp>
#include <rpc/msgpack/adaptor/define.hpp>

#include <functional>
#include <string>
#include <vector>

struct KeyValue {
  std::string key;
  std::string value;
};

enum class TaskType { kMap, kReduce, kWait, kExit };
MSGPACK_ADD_ENUM(TaskType)

enum class TaskStatus { kIdle, kAssigned, kFinished };
MSGPACK_ADD_ENUM(TaskStatus)

// Shared RPC contract. Scheduling timestamps and worker ownership are Master
// metadata: they are deliberately not part of the wire protocol.
struct Task {
  int taskId = -1;
  TaskType type = TaskType::kWait;
  std::vector<std::string> inputPaths;
  TaskStatus status = TaskStatus::kIdle;
  int nMap = 0;
  int nReduce = 0;
  int attempt = 0;

  MSGPACK_DEFINE(taskId, type, inputPaths, status, nMap, nReduce, attempt);

  bool isWork() const {
    return type == TaskType::kMap || type == TaskType::kReduce;
  }

  int partition(const std::string &key) const {
    return static_cast<int>(std::hash<std::string>{}(key) % nReduce);
  }
};

using MapFunction = std::vector<KeyValue> (*)(std::string filename,
                                              std::string contents);
using ReduceFunction = std::string (*)(std::string key,
                                       std::vector<std::string> values);

#endif
