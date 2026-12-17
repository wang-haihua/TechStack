#include <queue>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <iostream>
#include <thread>
#include <chrono>

template<typename T>
class threadsafe_queue {
private:
	mutable std::mutex mut;
	std::queue<T> data_queue;
	std::condition_variable data_cond; // 条件变量

public:
	threadsafe_queue() {};

	// 拷贝构造函数加锁
	threadsafe_queue(std::queue<T> const& other) {
		std::lock_guard<std::mutex> lk(other.mut);
		data_queue = other.data_queue;
	}

	// 写入加锁
	void push(T new_value) {
		std::lock_guard<std::mutex> lk(mut);
		data_queue.push(new_value);
		data_cond.notify_one(); // 调用notify_one()将会触发一个正在执行wait()的线程，去检查条件和wait()函数的返回状态
	}

	// 确定有数据再 pop
	std::shared_ptr<T> wait_and_pop() {
		std::unique_lock<std::mutex> lk(mut); // 使用 unique_lock 是因为 condition_variable::wait 需要临时解锁互斥量
		data_cond.wait(lk, [this](){ return !data_queue.empty();});
		std::shared_ptr<T> res(std::make_shared<T>(data_queue.front()));
		data_queue.pop();
		return res;
	}

	// 非阻塞 pop，没有直接返回 nullptr
	std::shared_ptr<T> try_pop() {
		std::lock_guard<std::mutex> lk(mut); // 使用 lock_guard 不需要等待，锁持有期间更短
		if (data_queue.empty()) 
			return std::shared_ptr<T>();

		std::shared_ptr<T> res(std::make_shared<T>(data_queue.front()));
		data_queue.pop();
		return res;
	}

	bool empty() {
		std::lock_guard<std::mutex> lk(mut);
		return data_queue.empty();
	}	
};

threadsafe_queue<int> queue;

// 生产者线程
void producer() {
    for (int i = 0; i < 5; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        std::cout << "Producing: " << i << std::endl;
        queue.push(i);
    }
    queue.push(-1);  // 发送结束信号
}

// 消费者线程（非阻塞式）
void consumer() {
    while (true) {
        std::shared_ptr<int> res = queue.wait_and_pop();  // 队列为空时自动阻塞等待
        
        if (*res == -1) break;  // 收到结束信号
        
        std::cout << "Consumed: " << *res << std::endl;
    }
}

int main() {
    std::thread t1(producer);
    std::thread t2(consumer);
    
    t1.join();
    t2.join();
    
    return 0;
}
