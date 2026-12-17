#include <stack>
#include <mutex>
#include <memory>
#include <exception>
#include <iostream>

// empty_stack 继承 execption 基类
struct empty_stack : std::exception {
	// 重写 execption 类的 what 函数
	const char* what() const noexcept override {
		return "empty stack!";
	}
};

template<typename T>
class threadsafe_stack {
private:
	std::stack<T> data;
	mutable std::mutex m; // 允许在 const 成员函数中修改该成员

public:
	threadsafe_stack() = default;

	// 拷贝构造函数
	threadsafe_stack(const threadsafe_stack& other) {
		std::lock_guard<std::mutex> guard(other.m); // 拷贝需要加锁
		data = other.data;
	}

	// 禁止赋值（避免死锁和复杂同步）
	threadsafe_stack& operator=(const threadsafe_stack&) = delete;

	void push(T new_value) {
		// 写入加锁
		std::lock_guard<std::mutex> guard(m);
		data.push(new_value);	
        std::cout << "Pushed: " << new_value << std::endl; 
	}

	std::shared_ptr<T> pop() {
		// pop 前先判空，判空访问需要加锁
		std::lock_guard<std::mutex> guard(m);
		if (data.empty()) {
			throw empty_stack{};
		}

		// pop 操作, 返回结果指针
		std::shared_ptr<T> const res(std::make_shared<T>(std::move(data.top())));
		data.pop();
        std::cout << "Popped: " << *res << std::endl; 
		return res;	
	}

	bool empty() {
		std::lock_guard<std::mutex> guard(m);
		return data.empty();
	}	
};


int main() {
    threadsafe_stack<int> stack;
    
    // 压入数据
    stack.push(42);
    stack.push(100);
    
    try {
        // 正常弹出
        auto val1 = stack.pop();
        
        // 再弹两次（第二次会异常）
        auto val2 = stack.pop();  // 成功，42
        auto val3 = stack.pop();  // 抛出 empty_stack!
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        // 输出: Error: empty stack!
    }
    
    return 0;
}
