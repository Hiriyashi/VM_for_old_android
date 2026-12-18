#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vm {

struct HeapStats {
    std::size_t capacityBytes = 0;
    std::size_t usedBytes = 0;
    std::size_t freeBytes = 0;
    std::size_t peakBytes = 0;
    std::size_t objectCount = 0;
};

class HandleTable {
public:
    std::size_t createHandle(std::int64_t objRef);
    void releaseHandle(std::size_t handleId);
    [[nodiscard]] std::int64_t get(std::size_t handleId) const;
    void set(std::size_t handleId, std::int64_t objRef);
    void clear() noexcept;
    [[nodiscard]] std::vector<std::int64_t> roots() const;

private:
    struct Slot {
        std::int64_t ref = 0;
        bool active = false;
    };
    std::vector<Slot> slots_;
};

class Heap {
public:
    static constexpr std::size_t kDefaultCapacity = 1024 * 1024; // 1 MiB

    explicit Heap(std::size_t capacityBytes = kDefaultCapacity);
    ~Heap();

    Heap(const Heap&) = delete;
    Heap& operator=(const Heap&) = delete;

    [[nodiscard]] void* allocate(std::size_t size, std::size_t alignment = 8);
    void recordFree(const void* ptr, std::size_t size);
    void reset() noexcept;

    [[nodiscard]] HeapStats stats() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }
    [[nodiscard]] std::size_t used() const noexcept { return used_; }
    [[nodiscard]] bool contains(const void* ptr) const noexcept;

private:
    std::uint8_t* arena_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t cursor_ = 0;
    struct FreeBlock {
        std::size_t offset;
        std::size_t size;
    };
    std::vector<FreeBlock> freeBlocks_;
    std::size_t used_ = 0;
    std::size_t peak_ = 0;
    std::size_t objectCount_ = 0;
    bool mapped_ = false;
};

} // namespace vm
