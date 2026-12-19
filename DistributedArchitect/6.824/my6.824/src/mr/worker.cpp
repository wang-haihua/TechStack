#include "mr/mr.h"
#include <chrono>
#include <cstddef>
#include <dlfcn.h>
#include <fstream>
#include <iostream>
#include <rpc/client.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using std::string;
using std::vector;

class Worker {
public:
  Worker(MapFunction map, ReduceFunction reduce)
      : map_(map), reduce_(reduce), rpcClient_("localhost", 8888) {}

  bool doMapTask(vector<string> input_paths);
  bool doReduceTask(vector<string> input_paths);

  void receiveAndReply() {
    while (true) {
      std::vector<string> input_paths =
          rpcClient_.call("AssignMapTask").as<vector<string>>();
      if (!input_paths.empty()) {
        const bool success = doMapTask(input_paths);
        rpcClient_.call("ReportMapTask", success);
        continue;
      }

      input_paths = rpcClient_.call("AssignReduceTask").as<vector<string>>();
      if (!input_paths.empty()) {
        const bool success = doReduceTask(input_paths);
        rpcClient_.call("ReportReduceTask", success);
        continue;
      }

      const bool done = rpcClient_.call("Done").as<bool>();
      if (done) {
        break;
      }

      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  }

private:
  MapFunction map_;
  ReduceFunction reduce_;
  rpc::client rpcClient_;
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

bool Worker::doMapTask(vector<string> input_paths) {
  string output_filename = "partition-0";
  std::ofstream output_file(output_filename, std::ios::binary);
  if (!output_file.is_open()) {
    return false;
  }

  for (const string &path : input_paths) {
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

  return true;
}

bool Worker::doReduceTask(vector<string> input_paths) {
  vector<KeyValue> intermediate;
  for (const string &path : input_paths) {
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

  worker.receiveAndReply();

  return 0;
}