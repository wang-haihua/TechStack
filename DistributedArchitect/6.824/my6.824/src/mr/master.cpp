#include "mr/mr.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <mutex>
#include <rpc/server.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace mr {
namespace {
using Clock = std::chrono::steady_clock;

struct Config {
  int reduceCount = 2;
  std::chrono::seconds taskTimeout{10};
  std::chrono::seconds workerTimeout{30};
  std::chrono::milliseconds maintenanceInterval{1000};
};

// Scheduler-only state. These fields don't cross process boundaries.
struct TaskRecord {
  Task task;
  TaskStatus status = TaskStatus::kIdle;
  Clock::time_point assignedAt{};
};

class Master {
public:
  Master(std::vector<std::string> inputPaths, Config config = {})
      : config_(validated(config, inputPaths)),
        mapTasks_(createMaps(std::move(inputPaths), config_)),
        reduceTasks_(createReduces(mapTasks_.size(), config_)) {}

  static Config validated(Config config,
                          const std::vector<std::string> &inputPaths) {
    if (inputPaths.empty() || config.reduceCount <= 0) {
      throw std::invalid_argument("MapReduce requires inputs and partitions");
    }
    return config;
  }

  Task assignTask(const std::string &workerId);
  void reportTask(const std::string &workerId, bool success, Task reported);
  void maintain();
  bool done() const;

private:
  std::vector<TaskRecord> &activeTasks();
  std::vector<TaskRecord> createMaps(std::vector<std::string> inputPaths,
                                     const Config &config) {
    std::vector<TaskRecord> tasks;
    for (std::string &path : inputPaths) {
      tasks.push_back({.task = {.taskId = static_cast<int>(tasks.size()),
                                .type = TaskType::kMap,
                                .inputPaths = {std::move(path)},
                                .nMap = static_cast<int>(inputPaths.size()),
                                .nReduce = config.reduceCount}});
    }
    return tasks;
  }

  std::vector<TaskRecord> createReduces(std::size_t mapCount,
                                        const Config &config) {
    std::vector<TaskRecord> tasks;
    for (int id = 0; id < config.reduceCount; ++id) {
      tasks.push_back({.task = {.taskId = id,
                                .type = TaskType::kReduce,
                                .nMap = static_cast<int>(mapCount),
                                .nReduce = config.reduceCount}});
    }
    return tasks;
  }

  bool mapsDone() const {
    return std::ranges::all_of(mapTasks_, [](const TaskRecord &record) {
      return record.status == TaskStatus::kFinished;
    });
  }

  void expireTasks();
  Config config_;
  std::vector<TaskRecord> mapTasks_;
  std::vector<TaskRecord> reduceTasks_;
  std::map<std::string, Clock::time_point> workers_;
  bool reduceStageEnded_ = false;
  mutable std::mutex mutex_;
};

static bool TaskRecordFinished(const TaskRecord &record) {
  return record.status == TaskStatus::kFinished;
}

std::vector<TaskRecord> &Master::activeTasks() {
  return mapsDone() ? reduceTasks_ : mapTasks_;
}

Task Master::assignTask(const std::string &workerId) {
  const std::lock_guard lock(mutex_);
  if (reduceStageEnded_) {
    workers_.erase(workerId);
    return Task{.type = TaskType::kExit};
  }

  workers_[workerId] = Clock::now();
  expireTasks();
  for (TaskRecord &record : activeTasks()) {
    if (record.status != TaskStatus::kIdle) {
      continue;
    }
    record.status = TaskStatus::kAssigned;
    record.assignedAt = Clock::now();
    ++record.task.attempt;
    std::clog << "[master] assigned worker=" << workerId << " type="
              << (record.task.type == TaskType::kMap ? "map" : "reduce")
              << " id=" << record.task.taskId
              << " attempt=" << record.task.attempt << '\n';
    return record.task;
  }
  return Task{.type = TaskType::kWait};
}

void Master::reportTask(const std::string &workerId, bool success,
                        Task reported) {
  const std::lock_guard lock(mutex_);
  if (reported.type == TaskType::kExit || reported.type == TaskType::kWait ||
      reported.taskId < 0) {
    return;
  }

  TaskRecord *record = nullptr;
  std::vector<TaskRecord> &tasks =
      reported.type == TaskType::kMap ? mapTasks_ : reduceTasks_;
  if (static_cast<std::size_t>(reported.taskId) < tasks.size()) {
    record = &tasks[reported.taskId];
  }

  // Idempotent: no finished-count duplicates or reverting after retries.
  if (record == nullptr || record->status != TaskStatus::kAssigned ||
      record->task.attempt != reported.attempt) {
    std::clog << "[master] ignored stale report worker=" << workerId
              << " id=" << reported.taskId << '\n';
    return;
  }

  workers_[workerId] = Clock::now();
  if (success) {
    record->status = TaskStatus::kFinished;
  } else {
    record->status = TaskStatus::kIdle;
  }

  reduceStageEnded_ = std::ranges::all_of(reduceTasks_, &TaskRecordFinished);
  std::clog << "[master] reported worker=" << workerId
            << " id=" << reported.taskId << " success=" << success << '\n';
}

void Master::expireTasks() {
  const auto now = Clock::now();
  for (TaskRecord &record : activeTasks()) {
    if (record.status == TaskStatus::kAssigned &&
        now - record.assignedAt > config_.taskTimeout) {
      std::clog << "[master] retry expired task " << record.task.taskId
                << " attempt " << record.task.attempt << '\n';
      record.status = TaskStatus::kIdle;
    }
  }
}

void Master::maintain() {
  const std::lock_guard lock(mutex_);
  expireTasks();

  if (!reduceStageEnded_) {
    return;
  }
  const auto now = Clock::now();
  for (auto it = workers_.begin(); it != workers_.end();) {
    if (now - it->second > config_.workerTimeout) {
      it = workers_.erase(it);
    } else {
      ++it;
    }
  }
}

bool Master::done() const {
  const std::lock_guard lock(mutex_);
  return reduceStageEnded_ && workers_.empty();
}

void serveMaster(int argc, char *argv[]) {
  if (argc < 2) {
    throw std::invalid_argument("Usage: master inputfile...");
  }

  Config config;
  Master master({argv + 1, argv + argc}, config);
  rpc::server server(8888);
  server.bind("assignTask", [&master](std::string workerId) {
    return master.assignTask(workerId);
  });
  server.bind("reportTask",
              [&master](std::string workerId, bool success, Task task) {
                master.reportTask(workerId, success, task);
              });
  server.async_run();
  while (!master.done()) {
    std::this_thread::sleep_for(config.maintenanceInterval);
    master.maintain();
  }
}
} // namespace
} // namespace mr

int main(int argc, char *argv[]) {
  try {
    mr::serveMaster(argc, argv);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << "[master] fatal: " << error.what() << std::endl;
    return 1;
  }
}
