#include "mr/mr.h"
#include <chrono>
#include <cstddef>
#include <iostream>
#include <map>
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
  Master(vector<string> files, int nReduce) : files_(files) {
    for (size_t i = 0; i < files.size(); i++) {
      map_tasks_.push_back({.taskId = static_cast<int>(i),
                            .type = TaskType::kMap,
                            .inputPaths = {files[i]},
                            .nMap = static_cast<int>(files.size()),
                            .nReduce = nReduce});
    }

    for (int i = 0; i < nReduce; i++) {
      reduce_tasks_.push_back({.taskId = i,
                               .type = TaskType::kReduce,
                               .nMap = static_cast<int>(map_tasks_.size()),
                               .nReduce = nReduce});
    }
  }

  void maintain() {
    const std::lock_guard<std::mutex> lock(mutex_);
    reclaimExpiredTasks();

    if (reduce_stage_end_) {
      const auto now = std::chrono::steady_clock::now();
      for (auto worker = workerList_.begin(); worker != workerList_.end();) {
        if (now - worker->second > std::chrono::seconds(30)) {
          clog << "[master] worker " << worker->first
               << " unreachable; no longer waiting for Exit\n";
          worker = workerList_.erase(worker);
        } else {
          ++worker;
        }
      }
    }
  }

  bool done() {
    const std::lock_guard<std::mutex> lock(mutex_);
    return reduce_stage_end_ && workerList_.empty();
  }

  Task assignTask(const string &workerId) {
    const std::lock_guard<std::mutex> lock(mutex_);

    if (reduce_stage_end_) {
      workerList_.erase(workerId);
      return Task{.type = TaskType::kExit};
    }

    workerList_[workerId] = std::chrono::steady_clock::now();
    reclaimExpiredTasks();

    if (!map_stage_end_) {
      for (Task &task : map_tasks_) {
        if (task.status == TaskStatus::kIdle) {
          return assign(task);
        }
      }
    } else {
      for (Task &task : reduce_tasks_) {
        if (task.status == TaskStatus::kIdle) {
          return assign(task);
        }
      }
    }

    return Task{.type = TaskType::kWait};
  }

  void reportTask(const string &workerId, bool success, const Task &task) {
    const std::lock_guard<std::mutex> lock(mutex_);

    vector<Task> *tasks = nullptr;
    if (task.type == TaskType::kMap) {
      tasks = &map_tasks_;
    } else if (task.type == TaskType::kReduce) {
      tasks = &reduce_tasks_;
    } else {
      return;
    }

    if (task.taskId < 0 || static_cast<size_t>(task.taskId) >= tasks->size()) {
      return;
    }

    Task &current = (*tasks)[task.taskId];
    if (current.status != TaskStatus::kAssigned ||
        current.attempt != task.attempt) {
      return; // Ignore duplicate reports and late reports from old attempts.
    }

    // A legitimate task report also proves that this Worker is alive.
    workerList_[workerId] = std::chrono::steady_clock::now();

    if (!success) {
      current.status = TaskStatus::kIdle;
      return;
    }

    current.status = TaskStatus::kFinished;
    if (task.type == TaskType::kMap) {
      ++map_finished_count_;
      map_stage_end_ = map_finished_count_ == map_tasks_.size();
    } else {
      ++reduce_finished_count_;
      reduce_stage_end_ = reduce_finished_count_ == reduce_tasks_.size();
    }

    clog << "[master] task " << task.taskId << " attempt " << task.attempt
         << " finished\n";
  }

private:
  Task assign(Task &task) {
    task.status = TaskStatus::kAssigned;
    task.assignTime = std::chrono::steady_clock::now();
    ++task.attempt;
    clog << "[master] assign task " << task.taskId << " attempt "
         << task.attempt << "\n";
    return task;
  }

  void reclaimExpiredTasks() {
    const auto now = std::chrono::steady_clock::now();
    vector<Task> &tasks = map_stage_end_ ? reduce_tasks_ : map_tasks_;

    for (Task &task : tasks) {
      if (task.status == TaskStatus::kAssigned &&
          now - task.assignTime > std::chrono::seconds(10)) {
        task.status = TaskStatus::kIdle;
        clog << "[master] task " << task.taskId << " timed out\n";
      }
    }
  }

  vector<string> files_;
  vector<Task> map_tasks_;
  vector<Task> reduce_tasks_;
  size_t map_finished_count_ = 0;
  size_t reduce_finished_count_ = 0;
  bool map_stage_end_ = false;
  bool reduce_stage_end_ = false;
  std::map<string, std::chrono::steady_clock::time_point> workerList_;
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
  Master master(inputPaths, 2);

  server.bind("assignTask", [&master](string workerId) {
    return master.assignTask(workerId);
  });
  server.bind("reportTask",
              [&master](string workerId, bool success, Task task) {
                master.reportTask(workerId, success, task);
              });
  server.async_run();

  while (!master.done()) {
    master.maintain();
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  clog << "[master] all tasks completed; workers have exited\n";
  return 0;
}
