// Orders that come and go, referred to by stable keys instead of pointers.
#include <leon/slot_map.hpp>

#include <iostream>

struct order {
    int id;
    int quantity;
    double price;
};

int main() {
    leon::slot_map<order> orders;
    const auto first = orders.insert(order{1001, 25, 101.50});
    const auto second = orders.insert(order{1002, 10, 99.75});

    orders.at(first).quantity -= 5; // partial fill
    orders.erase(second);           // cancelled

    std::cout << "second order still there? " << std::boolalpha << orders.contains(second) << '\n';

    const auto third = orders.insert(order{1003, 40, 100.25}); // reuses second's slot
    std::cout << "old key finds the new order? " << (orders.get(second) != nullptr) << '\n';

    for (const order& o : orders) { // contiguous, unordered
        std::cout << "order " << o.id << ": " << o.quantity << " @ " << o.price << '\n';
    }
    return orders.contains(third) ? 0 : 1;
}
