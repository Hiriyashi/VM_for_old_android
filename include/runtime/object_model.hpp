#pragma once

#include "runtime/heap.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vm {

enum class ObjKind : std::uint8_t {
    Instance = 1,
    Array = 2,
    String = 3
};

struct ObjectHeader {
    ObjKind kind = ObjKind::Instance;
    std::uint32_t classId = 0;
    std::uint32_t size = 0;
    bool marked = false;
    std::uint32_t identityHash = 0;
    std::size_t length = 0;

    [[nodiscard]] std::int64_t* slots() noexcept {
        return reinterpret_cast<std::int64_t*>(this + 1);
    }
    [[nodiscard]] const std::int64_t* slots() const noexcept {
        return reinterpret_cast<const std::int64_t*>(this + 1);
    }
    [[nodiscard]] char* chars() noexcept {
        return reinterpret_cast<char*>(this + 1);
    }
    [[nodiscard]] const char* chars() const noexcept {
        return reinterpret_cast<const char*>(this + 1);
    }
};

struct FieldMeta {
    std::string name;
    std::size_t index = 0;
    bool isRef = false;
};

struct ClassMeta {
    std::uint32_t id = 0;
    std::string name;
    std::int32_t parentId = -1;
    std::vector<FieldMeta> fields;
    std::unordered_map<std::string, std::string> methods;
    std::size_t totalFields = 0;
};

class ObjectRegistry {
public:
    std::uint32_t registerClass(ClassMeta meta);
    [[nodiscard]] const ClassMeta* findClass(std::uint32_t id) const;
    [[nodiscard]] const ClassMeta* findClassByName(const std::string& name) const;
    [[nodiscard]] bool isSubclassOf(std::uint32_t childId, std::uint32_t parentId) const;

    [[nodiscard]] ObjectHeader* allocateInstance(Heap& heap, std::uint32_t classId);
    [[nodiscard]] ObjectHeader* allocateArray(Heap& heap, std::size_t length);
    [[nodiscard]] ObjectHeader* internString(Heap& heap, const std::string& text);

    [[nodiscard]] ObjectHeader* asObject(std::int64_t ref) const;
    [[nodiscard]] bool isLiveObject(std::int64_t ref) const noexcept;
    [[nodiscard]] const std::vector<ObjectHeader*>& objects() const noexcept { return objects_; }
    [[nodiscard]] std::vector<ObjectHeader*>& objects() noexcept { return objects_; }
    [[nodiscard]] const std::unordered_map<std::string, ObjectHeader*>& internedStrings() const noexcept {
        return interned_;
    }
    void eraseFromLiveSet(const ObjectHeader* hdr) noexcept { liveSet_.erase(hdr); }

    void clear() noexcept;

private:
    std::vector<ClassMeta> classes_;
    std::unordered_map<std::string, std::uint32_t> classByName_;
    std::vector<ObjectHeader*> objects_;
    std::unordered_set<const ObjectHeader*> liveSet_;
    std::unordered_map<std::string, ObjectHeader*> interned_;
    std::uint32_t nextHash_ = 1;
};

} // namespace vm
