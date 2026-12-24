#include "mr/mr.h"
#include <chrono>
#include <cstddef>
#include <iostream>
#include <mutex>
#include <rpc/server.h>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

using std::clog;
using std::string;
using std::vector;

class Master {
public:
  Master(vector<string> files, int nReduce) : files_(files), nReduce_(nReduce) {
    for (size_t i = 0; i < files.size(); i++) {
      map_tasks_.push_back({.taskId = static_cast<int>(i),
                            .type = TaskType::kMap,
                            .inputPaths = {files[i]},
                            .status = TaskStatus::kIdle,
                            .nMap = static_cast<int>(files.size()),
                            .nReduce = nReduce});
    }

    for (int i = 0; i < nReduce; i++) {
      reduce_tasks_.push_back({.taskId = i,
                               .type = TaskType::kReduce,
                               .inputPaths = {},
                               .status = TaskStatus::kIdle,
                               .nMap = static_cast<int>(map_tasks_.size()),
                               .nReduce = nReduce});
    }
  }

  bool done() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return reduce_stage_end_ && workerList_.empty();
  }

  Task assignTask(string workerId) {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (reduce_stage_end_) {
      workerList_.erase(workerId);
      return Task{.type = TaskType::kExit};
    }

    workerList_.insert(workerId);

    if (map_stage_end_) {
      for (size_t i = 0; i < reduce_tasks_.size(); i++) {
        if (reduce_tasks_[i].status == TaskStatus::kIdle) {
          reduce_tasks_[i].status = TaskStatus::kAssigned;
          clog << "[master] assign reduce task "
               << std::to_string(reduce_tasks_[i].taskId) << " to worker "
               << workerId << std::endl;
          return reduce_tasks_[i];
        }
      }
    }

    for (size_t i = 0; i < map_tasks_.size(); i++) {
      if (map_tasks_[i].status == TaskStatus::kIdle) {
        map_tasks_[i].status = TaskStatus::kAssigned;
        clog << "[master] assign map task "
             << std::to_string(map_tasks_[i].taskId) << " with file "
             << map_tasks_[i].inputPaths[0] << " to worker " << workerId
             << std::endl;
        return map_tasks_[i];
      }
    }

    return Task{.type = TaskType::kWait};
  }

  void reportTask(bool success, Task task) {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (task.type == TaskType::kMap) {
      if (success) {
        map_tasks_[task.taskId].status = TaskStatus::kFinished;
        map_finished_count_++;
        if (map_finished_count_ == map_tasks_.size()) {
          map_stage_end_ = true;
          clog << "[master] map stage end.\n";
        }
      } else {
        // task 执行失败要重置为 kIdle
        map_tasks_[task.taskId].status = TaskStatus::kIdle;
      }
    }

    if (task.type == TaskType::kReduce) {
      if (success) {
        reduce_tasks_[task.taskId].status = TaskStatus::kFinished;
        reduce_finished_count_++;
        if (reduce_finished_count_ == reduce_tasks_.size()) {
          reduce_stage_end_ = true;
          clog << "[master] reduce stage end.\n";
        }
      } else {
        // task 执行失败要重置为 kIdle
        reduce_tasks_[task.taskId].status = TaskStatus::kIdle;
      }
    }

    clog << "[master] " << (task.type == TaskType::kMap ? "map" : "reduce")
         << " task " << task.taskId << (success ? " finished" : " failed")
         << ".\n";
  }

private:
  vector<string> files_;
  int nReduce_;

  vector<Task> map_tasks_;
  vector<Task> reduce_tasks_;
  bool map_stage_end_ = false;
  size_t map_finished_count_ = 0;
  bool reduce_stage_end_ = false;
  size_t reduce_finished_count_ = 0;
  std::mutex mutex_;
  std::unordered_set<string> workerList_;
};

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: master inputfile..." << std::endl;
    return 1;
  }

  vector<string> inputPaths;
  for (int i = 1; i < argc; i++) {
    inputPaths.push_back(argv[i]);
  }

  rpc::server server(8888);
  Master master = Master(inputPaths, 2);

  server.bind("assignTask", [&master](string workerId) {
    return master.assignTask(workerId);
  });
  server.bind("reportTask", [&master](bool success, Task task) {
    return master.reportTask(success, task);
  });
  server.bind("done", [&master]() { return master.done(); });
  server.async_run();

  clog << "[master] started on localhost:8888\n";

  while (!master.done()) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  server.stop();

  return 0;
}