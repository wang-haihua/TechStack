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
      map_tasks_.push_back({.task_id = int(i),
                            .type = TaskType::kMap,
                            .input_paths = {files[i]}});
    }

    vector<string> reduce_input_paths;
    for (size_t i = 0; i < map_tasks_.size(); i++) {
      reduce_input_paths.push_back("partition-" + std::to_string(i) + "-0");
    }

    reduce_task_ = Task{.task_id = 0,
                        .type = TaskType::kReduce,
                        .input_paths = reduce_input_paths};
  }

  bool Done() {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁
    return reduce_task_.status == TaskStatus::kFinished;
  }

  Task AssignTask() {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (reduce_task_.status == TaskStatus::kAssigned ||
        reduce_task_.status == TaskStatus::kFinished) {
      return Task{};
    }

    if (map_stage_end_) {
      if (reduce_task_.status == TaskStatus::kIdle) {
        reduce_task_.status = TaskStatus::kAssigned;
        clog << "[master] assign reduce task "
             << std::to_string(reduce_task_.task_id) << " with file "
             << reduce_task_.input_paths[0] << " to worker\n";
        return reduce_task_;
      }
    }

    for (size_t i = 0; i < map_tasks_.size(); i++) {
      if (map_tasks_[i].status == TaskStatus::kIdle) {
        map_tasks_[i].status = TaskStatus::kAssigned;
        clog << "[master] assign map task "
             << std::to_string(map_tasks_[i].task_id) << " with file "
             << map_tasks_[i].input_paths[0] << " to worker\n";
        return map_tasks_[i];
      }
    }

    return Task{};
  }

  void ReportTask(bool success, Task task) {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (success && task.type == TaskType::kMap) {
      map_tasks_[task.task_id].status = TaskStatus::kFinished;
      map_finished_count_++;
      if (map_finished_count_ == map_tasks_.size()) {
        map_stage_end_ = true;
        clog << "[master] map stage end.\n";
      }
    }

    if (success && task.type == TaskType::kReduce) {
      reduce_task_.status = TaskStatus::kFinished;
    }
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

  vector<string> input_paths;
  for (int i = 1; i < argc; i++) {
    input_paths.push_back(argv[i]);
  }

  rpc::server server(8888);
  Master master = Master(input_paths, 1);

  server.bind("AssignTask", [&master]() { return master.AssignTask(); });
  server.bind("ReportTask", [&master](bool success, Task task) {
    return master.ReportTask(success, task);
  });
  server.bind("Done", [&master]() { return master.Done(); });
  server.async_run();

  clog << "[master] started on localhost:8888\n";

  while (!master.Done()) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  std::this_thread::sleep_for(std::chrono::seconds(1));

  return 0;
}