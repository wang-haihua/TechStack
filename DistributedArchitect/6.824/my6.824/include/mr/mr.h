#ifndef MR_H
#define MR_H
#include <string>
#include <vector>

struct KeyValue {
  std::string key;
  std::string value;
};

// 定义函数指针类型 MapFunction 和 ReduceFunction
// 和 extern C 配置实现：插件侧到处稳定 C 符号名，宿主侧使用 dlsym 那地址并转换成统一的回调类型
using MapFunction = std::vector<KeyValue> (*)(std::string filename, std::string contents);
using ReduceFunction = std::string (*)(std::string key, std::vector<std::string> values);

#endif