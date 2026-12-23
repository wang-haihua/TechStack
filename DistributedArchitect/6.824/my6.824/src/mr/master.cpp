#include "mr/mr.h"
#include <chrono>
#include <cstddef>
#include <iostream>
#include <mutex>
#include <rpc/server.h>
#include <string>
#include <thread>
#include <vector>

using std::clog;
using std::string;
using std::vector;

class Master {
public:
  Master(vector<string> files, int nReduce) : files_(files), nReduce_(nReduce) {
    for (size_t i = 0; i < files.size(); i++) {
      map_tasks_.push_back(
          {.taskId = int(i), .type = TaskType::kMap, .inputPaths = {files[i]}});
    }

    vector<string> reduceInputPaths;
    for (size_t i = 0; i < map_tasks_.size(); i++) {
      reduceInputPaths.push_back("partition-" + std::to_string(i) + "-0");
    }

    reduce_task_ = Task{
        .taskId = 0, .type = TaskType::kReduce, .inputPaths = reduceInputPaths};
  }

  bool done() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return reduce_task_.status == TaskStatus::kFinished;
  }

  Task assignTask() {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (reduce_task_.status == TaskStatus::kAssigned ||
        reduce_task_.status == TaskStatus::kFinished) {
      return Task{};
    }

    if (map_stage_end_) {
      if (reduce_task_.status == TaskStatus::kIdle) {
        reduce_task_.status = TaskStatus::kAssigned;
        clog << "[master] assign reduce task "
             << std::to_string(reduce_task_.taskId) << " with file "
             << reduce_task_.inputPaths[0] << " to worker\n";
        return reduce_task_;
      }
    }

    for (size_t i = 0; i < map_tasks_.size(); i++) {
      if (map_tasks_[i].status == TaskStatus::kIdle) {
        map_tasks_[i].status = TaskStatus::kAssigned;
        clog << "[master] assign map task "
             << std::to_string(map_tasks_[i].taskId) << " with file "
             << map_tasks_[i].inputPaths[0] << " to worker\n";
        return map_tasks_[i];
      }
    }

    return Task{};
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
        reduce_task_.status = TaskStatus::kFinished;
      } else {
        reduce_task_.status = TaskStatus::kIdle;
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
  Task reduce_task_;
  bool map_stage_end_ = false;
  size_t map_finished_count_ = 0;
  std::mutex mutex_;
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
  Master master = Master(inputPaths, 1);

  server.bind("assignTask", [&master]() { return master.assignTask(); });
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