#include "engine.hpp"
using namespace sa;

int main() {
    int values[640];
    for (int n = 1; n <= 640; ++n) {
        // why: 同点の先頭、負の優先度、端数のある候補数でも選択順を維持する。
        for (int i = 0; i < n; ++i) values[i] = (i * 47 + n) % 31 - 32;
        for (int start : {0, n/2, n-1}) {
            assert(topPriority(values+start, values+n) == std::max_element(values+start, values+n));
        }
    }
}
