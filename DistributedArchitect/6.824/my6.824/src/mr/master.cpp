#include "mr/mr.h"
#include <chrono>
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
  Master(vector<string> files, int nReduce)
      : files_(files), nReduce_(nReduce) {}

  bool Done() {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁
    return map_finished_ && reduce_finished_;
  }

  Task AssignTask() {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (map_assigned_ == false) {
      map_assigned_ = true;
      clog << "[master] assign map task as 0\n";
      return Task{.task_id = 0, .type = TaskType::kMap, .input_paths = files_};
    }

    if (map_finished_ == true && reduce_assigned_ == false) {
      reduce_assigned_ = true;
      clog << "[master] assign reduce task as 1\n";
      return Task{.task_id = 1,
                  .type = TaskType::kReduce,
                  .input_paths = {"partition-0"}};
    }

    return Task{};
  }

  void ReportTask(bool success, Task task) {
    const std::lock_guard<std::mutex> lock(mutex_); // 共享状态读写要加锁

    if (task.type == TaskType::kMap) {
      if (success) {
        map_finished_ = true;
      } else {
        map_assigned_ = false;
      }
    } else if (task.type == TaskType::kReduce) {
      if (success) {
        reduce_finished_ = true;
      } else {
        reduce_assigned_ = false;
      }
    }
  }

private:
  vector<string> files_;
  int nReduce_;

  bool map_assigned_ = false;
  bool map_finished_ = false;
  bool reduce_assigned_ = false;
  bool reduce_finished_ = false;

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
  Master master = Master(input_paths, 10);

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