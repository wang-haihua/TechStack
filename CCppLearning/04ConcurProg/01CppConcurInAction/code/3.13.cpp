#include <map>
#include <string>
#include <mutex>
#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <boost/thread/shared_mutex.hpp>

struct dns_entry {
	std::string ip_addr;
	int ttl;

	dns_entry(): ip_addr(""), ttl(0) {}
	dns_entry(std::string ip, int t): ip_addr(ip), ttl(t) {}
};

class dns_cache {
private:
	std::map<std::string, dns_entry> entries;
	mutable boost::shared_mutex entry_mutex;
public:
	dns_entry find_entry(std::string const& domain) {
		// find 只加共享锁
		boost::shared_lock<boost::shared_mutex> lk(entry_mutex);
		std::map<std::string, dns_entry>::const_iterator const it = entries.find(domain);

		return it == entries.end() ? dns_entry() : it->second;
	};

	void update_or_add_entry(std::string const& domain, dns_entry const& dns_details) {
		// 写操作要加独占锁
		std::lock_guard<boost::shared_mutex> lk(entry_mutex);
		entries[domain] = dns_details;
	};
};

int main() {
    dns_cache cache;
    
    // ========== 初始化一些数据 ==========
    cache.update_or_add_entry("google.com", dns_entry("142.250.80.46", 300));
    cache.update_or_add_entry("github.com", dns_entry("140.82.121.4", 300));
    
    // ========== 模拟并发场景 ==========
    
    // 多个读线程（查询DNS）
    auto reader = [&cache](int id) {
        for (int i = 0; i < 3; ++i) {
            auto entry = cache.find_entry("google.com");
            if (entry.ip_addr.empty()) {
                std::cout << "[Reader " << id << "] 未找到记录\n";
            } else {
                std::cout << "[Reader " << id << "] 查询成功: " 
                          << entry.ip_addr << "\n";
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    };
    
    // 写线程（更新DNS）
    auto writer = [&cache]() {
        for (int i = 0; i < 2; ++i) {
            cache.update_or_add_entry(
                "example.com", 
                dns_entry("93.184.216.34", 300)
            );
            std::cout << "[Writer] 已更新 example.com\n";
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
        }
    };
    
    // 启动线程：3个读线程 + 1个写线程
    std::vector<std::thread> threads;
    for (int i = 0; i < 3; ++i) {
        threads.emplace_back(reader, i + 1);
    }
    threads.emplace_back(writer);
    
    for (auto& t : threads) {
        t.join();
    }
    
    return 0;
}

// g++ -g 3.13.cpp -o 3.13.out -lboost_thread -lpthread
