// A producer thread hands work to a consumer thread without locks.
#include <leon/spsc_queue.hpp>

#include <iostream>
#include <string>
#include <thread>

int main() {
    leon::spsc_queue<std::string> queue(4);

    std::thread producer([&queue] {
        for (int i = 1; i <= 10; ++i) {
            while (!queue.try_push("message " + std::to_string(i))) {
                std::this_thread::yield(); // full: let the consumer catch up
            }
        }
    });

    for (int received = 0; received < 10;) {
        if (const std::string* message = queue.front()) {
            std::cout << *message << '\n';
            queue.pop();
            ++received;
        } else {
            std::this_thread::yield();
        }
    }

    producer.join();
}
