#include "mr/mr.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <rpc/client.h>
#include <rpc/rpc_error.h>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace mr {
namespace {
using std::string;
using std::vector;
using namespace std::literals;

class Plugin {
public:
  explicit Plugin(const string &path) : handle_(load(path)) {
    map_ = find<MapFunction>(path, "Map");
    reduce_ = find<ReduceFunction>(path, "Reduce");
  }

  Plugin(const Plugin &) = delete;
  Plugin &operator=(const Plugin &) = delete;
  ~Plugin() { dlclose(handle_); }

  MapFunction map() const { return map_; }
  ReduceFunction reduce() const { return reduce_; }

private:
  static void *load(const string &path) {
    void *handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (handle == nullptr) {
      throw std::runtime_error("dlopen failed: " + path + ": " + dlerror());
    }
    return handle;
  }

  template <typename Fn> Fn find(const string &path, const char *name) {
    auto fn = reinterpret_cast<Fn>(dlsym(handle_, name));
    if (fn == nullptr) {
      throw std::runtime_error("Plugin " + path + " lacks symbol " + name);
    }
    return fn;
  }

  void *handle_;
  MapFunction map_;
  ReduceFunction reduce_;
};

class OutputFile {
public:
  OutputFile(string outputPath, const Task &task)
      : outputPath_(std::move(outputPath)),
        tempPath_(outputPath_ + ".tmp." + std::to_string(task.attempt)),
        stream_(tempPath_, std::ios::binary | std::ios::trunc) {
    if (!stream_.is_open()) {
      throw std::runtime_error("Cannot open temporary output " + tempPath_);
    }
  }

  OutputFile(const OutputFile &) = delete;
  OutputFile &operator=(const OutputFile &) = delete;
  OutputFile &operator=(OutputFile &&) = delete;

  OutputFile(OutputFile &&other) noexcept
      : outputPath_(std::move(other.outputPath_)),
        tempPath_(std::move(other.tempPath_)),
        stream_(std::move(other.stream_)), committed_(other.committed_) {}

  ~OutputFile() {
    if (!committed_) {
      std::error_code ignored;
      std::filesystem::remove(tempPath_, ignored);
    }
  }

  std::ofstream &stream() { return stream_; }

  void commit() {
    stream_.flush();
    stream_.close();
    if (stream_.fail()) {
      throw std::runtime_error("Failed to write " + tempPath_);
    }
    if (std::rename(tempPath_.c_str(), outputPath_.c_str()) != 0) {
      throw std::system_error(errno, std::generic_category(),
                              "Cannot atomically publish " + outputPath_);
    }
    committed_ = true;
  }

private:
  string outputPath_;
  string tempPath_;
  std::ofstream stream_;
  bool committed_ = false;
};

class Worker {
public:
  Worker(MapFunction map, ReduceFunction reduce, string workerId,
         string masterHost = "localhost", std::uint16_t masterPort = 8888)
      : map_(map), reduce_(reduce), workerId_(std::move(workerId)),
        host_(std::move(masterHost)), port_(masterPort) {
    if (workerId_.empty()) {
      throw std::invalid_argument("Worker ID must not be empty");
    }
  }

  void run() {
    while (true) {
      try {
        rpc::client client(host_, port_);
        client.set_timeout(30000);
        Task task = client.call("assignTask", workerId_).as<Task>();
        if (task.type == TaskType::kExit) {
          return;
        }
        if (task.type == TaskType::kWait) {
          pauseBeforePoll();
          continue;
        }

        bool success = false;
        try {
          execute(task);
          success = true;
        } catch (const std::exception &error) {
          std::cerr << "[worker] execution failed id=" << task.taskId
                    << " attempt=" << task.attempt << ": " << error.what()
                    << '\n';
        }

        client.call("reportTask", workerId_, success, task);
        std::clog << "[worker] completed type=" << static_cast<int>(task.type)
                  << " id=" << task.taskId << " attempt=" << task.attempt
                  << " success=" << success << '\n';
        if (success) {
          continue; // Poll immediately while more work may be available.
        }
      } catch (const std::system_error &error) {
        std::cerr << "[worker] connection error: " << error.what() << '\n';
      } catch (const rpc::timeout &error) {
        std::cerr << "[worker] RPC timeout: " << error.what() << '\n';
      } catch (const rpc::rpc_error &error) {
        std::cerr << "[worker] RPC server error in "
                  << error.get_function_name() << ": " << error.what() << '\n';
      }
      pauseBeforePoll();
    }
  }

private:
  static void pauseBeforePoll() { std::this_thread::sleep_for(1s); }

  void execute(const Task &task) {
    switch (task.type) {
    case TaskType::kMap:
      executeMap(task);
      return;
    case TaskType::kReduce:
      executeReduce(task);
      return;
    case TaskType::kWait:
    case TaskType::kExit:
      throw std::invalid_argument("Control task cannot be executed");
    }
  }

  void executeMap(const Task &task) {
    std::vector<OutputFile> outputs;
    outputs.reserve(task.nReduce);
    for (int id = 0; id < task.nReduce; ++id) {
      outputs.emplace_back("partition-" + std::to_string(task.taskId) + "-" +
                               std::to_string(id),
                           task);
    }

    for (const string &path : task.inputPaths) {
      for (const KeyValue &record : map_(path, read(path))) {
        outputs[task.partition(record.key)].stream()
            << record.key << '\t' << record.value << '\n';
      }
    }

    for (OutputFile &output : outputs) {
      output.commit();
    }
  }

  void executeReduce(const Task &task) {
    vector<KeyValue> values;
    for (int mapId = 0; mapId < task.nMap; ++mapId) {
      const string path = "partition-" + std::to_string(mapId) + "-" +
                          std::to_string(task.taskId);
      readIntermediate(path, &values);
    }
    std::ranges::sort(values, [](const KeyValue &a, const KeyValue &b) {
      return a.key < b.key;
    });

    OutputFile output("mr-out-" + std::to_string(task.taskId), task);
    size_t groupStart = 0;
    while (groupStart < values.size()) {
      size_t groupEnd = groupStart;
      while (groupEnd < values.size() &&
             values[groupEnd].key == values[groupStart].key) {
        ++groupEnd;
      }

      vector<string> arguments;
      arguments.reserve(groupEnd - groupStart);
      for (size_t i = groupStart; i < groupEnd; ++i) {
        arguments.push_back(values[i].value);
      }
      output.stream() << values[groupStart].key << ' '
                      << reduce_(values[groupStart].key, arguments) << '\n';
      groupStart = groupEnd;
    }
    output.commit();
  }

  static string read(const string &path) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
      throw std::runtime_error("Cannot open input file " + path);
    }
    string content(std::istreambuf_iterator<char>{input}, {});
    if (!input.good() && !input.eof()) {
      throw std::runtime_error("Failed to read input file " + path);
    }
    return content;
  }

  static void readIntermediate(const string &path, vector<KeyValue> *payload) {
    std::ifstream input(path);
    if (!input.is_open()) {
      throw std::runtime_error("Cannot read intermediate " + path);
    }
    string line;
    while (std::getline(input, line)) {
      const auto delimiter = line.find('\t');
      if (delimiter == string::npos) {
        throw std::runtime_error("Corrupted intermediate " + path);
      }
      payload->push_back(
          {line.substr(0, delimiter), line.substr(delimiter + 1)});
    }
    if (input.bad()) {
      throw std::runtime_error("Failed to read intermediate " + path);
    }
  }

  MapFunction map_;
  ReduceFunction reduce_;
  string workerId_;
  string host_;
  std::uint16_t port_;
};

void runWorker(int argc, char *argv[]) {
  if (argc != 3 || string(argv[2]).empty()) {
    throw std::invalid_argument("Usage: worker pluginPath workerId");
  }
  const Plugin plugin(argv[1]);
  Worker(plugin.map(), plugin.reduce(), argv[2]).run();
}
} // namespace
} // namespace mr

int main(int argc, char *argv[]) {
  try {
    mr::runWorker(argc, argv);
    return 0;
  } catch (const std::exception &error) {
    std::cerr << "[worker] fatal: " << error.what() << std::endl;
    return 1;
  }
}
