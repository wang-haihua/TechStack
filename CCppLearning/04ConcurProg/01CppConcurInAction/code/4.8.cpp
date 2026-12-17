#include <iostream>
#include <future>
#include <thread>

// std::future (读端) 和 std::promise (写端) 是 C++11 并发编程中的一对核心机制，用于线程间传递结果

void producer(std::promise<int> p) {
	// 写端线程 sleep
	std::this_thread::sleep_for(std::chrono::seconds(1));

	// promise 设置值
	p.set_value(42);
}

// promise 传递异常给 future
void risky_task(std::promise<int> p) {
    try {
        // 抛出异常
        throw std::runtime_error("计算失败！");
        p.set_value(42);  
    } catch (...) {
        p.set_exception(std::current_exception());  // set_exception 传递异常
    }
}


int main() {
	/* 线程间单向传递 */
    std::promise<int> prom;           // 创建 promise
    std::future<int> fut = prom.get_future();  // 获取关联的 future
    std::thread t(producer, std::move(prom));  // promise 必须 move
    std::cout << "等待结果..." << std::endl;
    int result = fut.get();  // 阻塞等待，直到 set_value
    std::cout << "结果: " << result << std::endl;
    t.join();

	/* 通过 promise 传递异常 */
	std::promise<int> p;
    fut = p.get_future();
    std::thread(risky_task, std::move(p)).detach();
    try {
        int val = fut.get();  // 会重新抛出异常
    } catch (const std::exception& e) {
        std::cout << "捕获异常: " << e.what() << std::endl;
    }

	/* 多线程读取使用 shared_future */
	std::promise<int> p2;
	std::shared_future<int> sf = p2.get_future().share(); // std::shared_future 可以复制，多线程共享
    auto worker = [sf](int id) {
        int val = sf.get();  // 多个线程都能 get，不会消耗状态
        std::cout << "线程 " << id << " 得到: " << val << std::endl;
    };
    std::thread t1(worker, 1);
    std::thread t2(worker, 2);
    p2.set_value(100);  // 广播给所有 shared_future
    t1.join(); t2.join();
}
