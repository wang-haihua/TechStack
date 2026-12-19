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

  bool Done() { return map_finished_ && reduce_finished_; }

  vector<string> AssignMapTask() {
    if (map_assigned_ == false) {
      map_assigned_ = true;
      return files_;
    }

    return {};
  }

  vector<string> AssignReduceTask() {
    if (map_finished_ && !reduce_assigned_ && !reduce_finished_) {
      reduce_assigned_ = true;
      return {"partition-0"};
    }

    return {};
  }

  void ReportMapTask(bool success) {
    if (success) {
      map_finished_ = true;
    } else {
      map_assigned_ = false;
    }
  }

  void ReportReduceTask(bool success) {
    if (success) {
      reduce_finished_ = true;
    } else {
      reduce_assigned_ = false;
    }
  }

  void receiveAndReply();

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

  server.bind("AssignMapTask", [&master]() { return master.AssignMapTask(); });
  server.bind("AssignReduceTask",
              [&master]() { return master.AssignReduceTask(); });
  server.bind("ReportMapTask", [&master](bool success) {
    return master.ReportMapTask(success);
  });
  server.bind("ReportReduceTask", [&master](bool success) {
    return master.ReportReduceTask(success);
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