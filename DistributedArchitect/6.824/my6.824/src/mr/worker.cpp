#include "mr/mr.h"
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <rpc/client.h>
#include <rpc/rpc_error.h>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

using std::clog;
using std::string;
using std::vector;

class Worker {
public:
  Worker(MapFunction map, ReduceFunction reduce, string workerId)
      : map_(map), reduce_(reduce), workerId_(workerId) {}

  bool doMapTask(Task task);
  bool doReduceTask(Task task);

  void run() {
    while (true) {
      try { // Worker 进行 rpc 重试，避免 master 没启动直接挂掉
        rpc::client client("localhost", 8888);

        clog << "[worker] try to ask master for assigning task\n";
        Task task = client.call("assignTask", workerId_).as<Task>();

        bool success = false;
        switch (task.type) {
        case TaskType::kMap:
          success = doMapTask(task);
          break;
        case TaskType::kReduce:
          success = doReduceTask(task);
          break;
        case TaskType::kWait:
          std::this_thread::sleep_for(std::chrono::seconds(1));
          continue;
        case TaskType::kExit:
          return;
        }

        client.call("reportTask", workerId_, success, task);
        clog << "[worker] task " << task.taskId
             << (success ? " succeeded\n" : " failed\n");
      } catch (const std::system_error &error) {
        std::cerr << "[worker] RPC connection failed: " << error.what()
                  << "; retrying after 1 second\n";
      } catch (const rpc::timeout &error) {
        std::cerr << "[worker] RPC timed out: " << error.what()
                  << "; retrying after 1 second\n";
      } catch (const rpc::rpc_error &error) {
        std::cerr << "[worker] RPC request failed: " << error.what()
                  << "; retrying after 1 second\n";
      }

      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
  }

private:
  static bool commitFile(const string &outputPath, const string &tempPath,
                         std::ofstream *outputFile);
  static void cleanupFile(const string &path);

  MapFunction map_;
  ReduceFunction reduce_;
  string workerId_;
};

bool readAll(const string path, string *contents) {
  std::ifstream inputFile{path, std::ios::binary};
  if (!inputFile.is_open()) {
    return false;
  }

  contents->assign(std::istreambuf_iterator<char>{inputFile},
                   std::istreambuf_iterator<char>{});

  return !inputFile.bad();
}

// 文件原子写入：先写临时文件，成功后原子重命名，避免读到半成品文件
bool Worker::commitFile(const string &outputPath, const string &tempPath,
                        std::ofstream *outputFile) {
  outputFile->flush();
  outputFile->close();

  if (!outputFile->fail() &&
      std::rename(tempPath.c_str(), outputPath.c_str()) == 0) {
    return true;
  }

  std::cerr << "Failed to commit output: " << tempPath << std::endl;
  cleanupFile(tempPath);
  return false;
}

void Worker::cleanupFile(const string &path) {
  std::error_code error;
  std::filesystem::remove(path, error);
}

bool Worker::doMapTask(Task task) {
  // 批量创建 partition 中间文件，没数据的也保留空文件
  vector<std::ofstream> outputFiles(task.nReduce);
  vector<string> tempPaths(task.nReduce);
  vector<string> outputPaths(task.nReduce);

  for (int partition = 0; partition < task.nReduce; ++partition) {
    outputPaths[partition] = "partition-" + std::to_string(task.taskId) + "-" +
                             std::to_string(partition);
    tempPaths[partition] =
        outputPaths[partition] + ".tmp." + std::to_string(task.attempt);
    outputFiles[partition].open(tempPaths[partition],
                                std::ios::binary | std::ios::trunc);
    if (!outputFiles[partition].is_open()) {
      cleanupFile(tempPaths[partition]);
      return false;
    }
  }

  for (const string &path : task.inputPaths) {
    string contents;
    if (!readAll(path, &contents)) {
      std::cerr << "Failed to read: " << path << std::endl;
      return false;
    }

    vector<KeyValue> intermediate = map_(path, contents);
    for (const KeyValue &record : intermediate) {
      const int partition =
          static_cast<int>(std::hash<string>{}(record.key) % task.nReduce);
      outputFiles[partition] << record.key << "\t" << record.value << "\n";
    }
  }

  for (int partition = 0; partition < task.nReduce; ++partition) {
    if (!commitFile(outputPaths[partition], tempPaths[partition],
                    &outputFiles[partition])) {
      return false;
    }
  }

  clog << "[worker] finished map task " << task.taskId << "\n";

  return true;
}

bool Worker::doReduceTask(Task task) {
  vector<KeyValue> intermediate;
  for (int i = 0; i < task.nMap; i++) {
    const string inputPath =
        "partition-" + std::to_string(i) + "-" + std::to_string(task.taskId);
    std::ifstream inputFile{inputPath, std::ios::binary};
    if (!inputFile.is_open()) {
      return false;
    }

    string line;
    while (std::getline(inputFile, line)) {
      const size_t separator = line.find('\t');

      intermediate.push_back(
          {line.substr(0, separator), line.substr(separator + 1)});
    }

    if (inputFile.bad()) {
      return false;
    }
    clog << "[worker] reduce task " << task.taskId << " reads file "
         << inputPath << std::endl;
  }

  std::sort(intermediate.begin(), intermediate.end(),
            [](KeyValue a, KeyValue b) { return a.key < b.key; });

  const string outputPath = "mr-out-" + std::to_string(task.taskId);
  const string tempPath = outputPath + ".tmp." + std::to_string(task.attempt);
  std::ofstream outputFile(tempPath, std::ios::binary | std::ios::trunc);
  if (!outputFile.is_open()) {
    cleanupFile(tempPath);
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
    outputFile << intermediate[i].key << ' ' << output << '\n';

    // 避免重复
    i = j - 1;
  }

  if (!commitFile(outputPath, tempPath, &outputFile)) {
    return false;
  }

  clog << "[worker] finished reduce task " << task.taskId << "\n";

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
  if (argc < 3) {
    std::cerr << "Usage: worker xxx.so <workerId>" << std::endl;
    return 1;
  }

  std::pair<MapFunction, ReduceFunction> funcs = loadFunc(argv[1]);
  string workerId = argv[2];
  Worker worker = Worker(funcs.first, funcs.second, workerId);

  worker.run();

  return 0;
}