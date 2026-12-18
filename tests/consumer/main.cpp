#include <leon/functional.hpp>
#include <leon/segment_tree.hpp>
#include <leon/slot_map.hpp>
#include <leon/spsc_queue.hpp>

int main() {
    leon::slot_map<int> map;
    const auto key = map.insert(1);

    leon::spsc_queue<int> queue(2);
    queue.try_push(2);

    const leon::segment_tree<int, leon::maximum> tree({map.at(key), *queue.front(), 3});
    return tree.all() == 3 ? 0 : 1;
}
