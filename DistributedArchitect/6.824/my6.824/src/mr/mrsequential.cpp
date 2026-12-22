
#include <cstddef>
#include <dlfcn.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "mr/mr.h"

using std::string;
using std::vector;

std::pair<MapFunction, ReduceFunction> LoadFunc(const string &filename) {
  void *handle = dlopen(filename.c_str(), RTLD_NOW | RTLD_LOCAL);
  if (handle == nullptr) {
    throw std::runtime_error("Cannot load plugin " + filename + ": " +
                             string(dlerror()));
  }

  MapFunction map = reinterpret_cast<MapFunction>(dlsym(handle, "Map"));
  if (map == nullptr) {
    dlclose(handle);
    throw std::runtime_error("Cannot find Map in " + filename + ": " +
                             string(dlerror()));
  }

  ReduceFunction reduce =
      reinterpret_cast<ReduceFunction>(dlsym(handle, "Reduce"));
  if (reduce == nullptr) {
    dlclose(handle);
    throw std::runtime_error("Cannot find Reduce in " + filename + ": " +
                             string(dlerror()));
  }

  return {map, reduce};
}

bool ReadAll(const string path, string *contents) {
  std::ifstream input_file{path, std::ios::binary};
  if (!input_file.is_open()) {
    return false;
  }

  contents->assign(std::istreambuf_iterator<char>{input_file},
                   std::istreambuf_iterator<char>{});

  return !input_file.bad();
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " <file>\n";
    return 1;
  }

  std::pair<MapFunction, ReduceFunction> funcs = LoadFunc(argv[1]);
  MapFunction map = funcs.first;
  ReduceFunction reduce = funcs.second;

  // 读文件 进行 map 计算
  vector<string> input_paths;
  for (int index = 2; index < argc; index++) {
    input_paths.push_back(argv[index]);
  }

  vector<KeyValue> intermediate;
  for (const string &path : input_paths) {
    string contents;
    if (!ReadAll(path, &contents)) {
      std::cerr << "Failed to read: " << path << "\n";
      return 1;
    }
    vector<KeyValue> interPerFile = map(path, contents);
    intermediate.insert(intermediate.end(), interPerFile.begin(),
                        interPerFile.end());
  }

  // 根据 map 结果进行 reduce 计算
  std::sort(intermediate.begin(), intermediate.end(),
            [](KeyValue a, KeyValue b) { return a.key < b.key; });

  string output_filename = "mr-out-0";
  std::ofstream output_file(output_filename, std::ios::binary);
  if (!output_file.is_open()) {
    return 1;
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
    string output = reduce(intermediate[i].key, values);

    // 输出到结果文件
    output_file << intermediate[i].key << ' ' << output << '\n';

    // 避免重复
    i = j - 1;
  }

  output_file.close();

  return 0;
}
