
#include "mr/mr.h"

using std::string;
using std::vector;

bool IsWordSeparator(char ch) { return std::isalpha(ch) == 0; }

// extern "C" 保证符号名稳定，symbol 命名和函数名一致，避免 C++ 编译器的名字修饰修改
extern "C"
vector<KeyValue> Map(string filename, string contents) {
  vector<KeyValue> kv_arr;
  size_t position = 0;

  while (position < contents.size()) {
    // skip sep
    while (position < contents.size() && IsWordSeparator(contents[position])) {
      ++position;
    }

    // catch word
    size_t start = position;
    while (position < contents.size() && !IsWordSeparator(contents[position])) {
      ++position;
    }

    if (start < position) {
      kv_arr.push_back({contents.substr(start, position - start), "1"});
    }
  }

  return kv_arr;
}

extern "C"
string Reduce(string key, vector<string> values) {
  return std::to_string(values.size());
}
