#include <cstdint>
#include <cstdio>
#include <memory>

int main()
{
    constexpr uint8_t types[] = {1, 1, 1,  2, 1, 1, 1, 1, 1, 1, 3, 3, 3,  2, 28, 2, 3, 3, 2, 2,
                                 3, 3, 28, 4, 3, 1, 1, 1, 1, 1, 1, 2, 28, 3, 28, 2, 2, 2, 2};
    auto memory = std::make_unique<uint8_t[]>(4096);
    volatile auto* fields = memory.get();
    for (size_t i = 0; i < sizeof(types); ++i) {
        fields[i * 24] = types[i];
    }
    std::puts("ready");
    std::fflush(stdout);
    while (std::getchar() == '?') {
        std::printf("%d %d %d\n", fields[8], fields[32], fields[56]);
        std::fflush(stdout);
    }
    return 0;
}
