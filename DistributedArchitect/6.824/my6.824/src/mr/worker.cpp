#include "mr/mr.h"
#include <chrono>
#include <cstddef>
#include <dlfcn.h>
#include <fstream>
#include <iostream>
#include <rpc/client.h>
#include <rpc/rpc_error.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using std::clog;
using std::string;
using std::vector;

class Worker {
public:
  Worker(MapFunction map, ReduceFunction reduce) : map_(map), reduce_(reduce) {}

  bool doMapTask(Task task);
  bool doReduceTask(Task task);

  void run() {
    while (true) {
      rpc::client client("localhost", 8888);

      clog << "[worker] try to ask master for assinging task\n";
      Task task = client.call("AssignTask").as<Task>();

      bool success = false;
      bool has_task = false;

      switch (task.type) {
      case TaskType::kMap:
        success = doMapTask(task);
        has_task = true;
        break;
      case TaskType::kReduce:
        success = doReduceTask(task);
        has_task = true;
        break;
      case TaskType::kNone:
        has_task = false;
        break;
      }

      if (has_task) {
        client.call("ReportTask", success, task);
        clog << "[worker] perform " << task.task_id << " successfully\n";
      }

      if (client.call("Done").as<bool>()) {
        break;
      }

      std::this_thread::sleep_for(std::chrono::seconds(3));
    }
  }

private:
  MapFunction map_;
  ReduceFunction reduce_;
};

bool readAll(const string path, string *contents) {
  std::ifstream input_file{path, std::ios::binary};
  if (!input_file.is_open()) {
    return false;
  }

  contents->assign(std::istreambuf_iterator<char>{input_file},
                   std::istreambuf_iterator<char>{});

  return !input_file.bad();
}

bool Worker::doMapTask(Task task) {
  string output_filename = "partition-" + std::to_string(task.task_id) + "-0";
  std::ofstream output_file(output_filename, std::ios::binary);
  if (!output_file.is_open()) {
    return false;
  }

  for (const string &path : task.input_paths) {
    string contents;
    if (!readAll(path, &contents)) {
      std::cerr << "Failed to read: " << path << std::endl;
      return false;
    }
    vector<KeyValue> interPerFile = map_(path, contents);
    for (const KeyValue &record : interPerFile) {
      output_file << record.key << "\t" << record.value << "\n";
    }
  }

  output_file.close();

  clog << "[worker] finised map task " << task.task_id << ".\n";

  return true;
}

bool Worker::doReduceTask(Task task) {
  vector<KeyValue> intermediate;
  for (const string &path : task.input_paths) {
    std::ifstream input_file{path, std::ios::binary};
    if (!input_file.is_open()) {
      return false;
    }

    string line;
    while (std::getline(input_file, line)) {
      const size_t separator = line.find('\t');

      intermediate.push_back(
          {line.substr(0, separator), line.substr(separator + 1)});
    }

    if (input_file.bad()) {
      return false;
    }
    clog << "[worker] reduce task " << task.task_id << " reads file " << path
         << std::endl;
  }

  std::sort(intermediate.begin(), intermediate.end(),
            [](KeyValue a, KeyValue b) { return a.key < b.key; });

  string output_filename = "mr-out-0";
  std::ofstream output_file(output_filename, std::ios::binary);
  if (!output_file.is_open()) {
    return false;
  }

  for (size_t i = 0; i < intermediate.size(); i++) {
    // 找到重复的 key
    size_t j = i + 1;
    while (j < intermediate.size() &&
           intermediate[j].key == intermediate[j - 1].key) {
      j++;
    }

    // 收集重复 key 的 value
    vector<string> values;
    for (size_t k = i; k < j; k++) {
      values.push_back(intermediate[k].value);
    }

    // reduce 计算
    string output = reduce_(intermediate[i].key, values);

    // 输出到结果文件
    output_file << intermediate[i].key << ' ' << output << '\n';

    // 避免重复
    i = j - 1;
  }

  output_file.close();

  clog << "[worker] finised reduce task " << task.task_id << ".\n";

  return true;
}

std::pair<MapFunction, ReduceFunction> loadFunc(const string &filename) {
  void *handle = dlopen(filename.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (handle == nullptr) {
    dlclose(handle);
    std::runtime_error("Cannot load plugin " + filename + string(dlerror()));
  }

  MapFunction map = (MapFunction)dlsym(handle, "Map");
  if (map == nullptr) {
    dlclose(handle);
    std::runtime_error("Cannot find map in" + filename + string(dlerror()));
  }

  ReduceFunction reduce = (ReduceFunction)dlsym(handle, "Reduce");
  if (reduce == nullptr) {
    dlclose(handle);
    std::runtime_error("Cannot find reduce in" + filename + string(dlerror()));
  }

  return {map, reduce};
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: worker xxx.so" << std::endl;
    return 1;
  }

  std::pair<MapFunction, ReduceFunction> funcs = loadFunc(argv[1]);
  Worker worker = Worker(funcs.first, funcs.second);

  worker.run();

  return 0;
}