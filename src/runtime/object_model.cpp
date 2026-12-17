#include "runtime/object_model.hpp"
#include "core/error.hpp"

#include <cstring>
#include <limits>
#include <utility>

namespace vm {

std::uint32_t ObjectRegistry::registerClass(ClassMeta meta) {
    const std::uint32_t id = static_cast<std::uint32_t>(classes_.size());
    meta.id = id;
    std::size_t baseFields = 0;
    if (meta.parentId >= 0 && static_cast<std::size_t>(meta.parentId) < classes_.size()) {
        baseFields = classes_[static_cast<std::size_t>(meta.parentId)].totalFields;
    }
    for (std::size_t i = 0; i < meta.fields.size(); ++i) {
        meta.fields[i].index = baseFields + i;
    }
    meta.totalFields = baseFields + meta.fields.size();
    classByName_[meta.name] = id;
    classes_.push_back(std::move(meta));
    return id;
}

const ClassMeta* ObjectRegistry::findClass(std::uint32_t id) const {
    if (id >= classes_.size()) return nullptr;
    return &classes_[id];
}

const ClassMeta* ObjectRegistry::findClassByName(const std::string& name) const {
    auto it = classByName_.find(name);
    if (it == classByName_.end()) return nullptr;
    return findClass(it->second);
}

bool ObjectRegistry::isSubclassOf(std::uint32_t childId, std::uint32_t parentId) const {
    std::int32_t cur = static_cast<std::int32_t>(childId);
    while (cur >= 0 && static_cast<std::size_t>(cur) < classes_.size()) {
        if (static_cast<std::uint32_t>(cur) == parentId) return true;
        cur = classes_[static_cast<std::size_t>(cur)].parentId;
    }
    return false;
}

ObjectHeader* ObjectRegistry::allocateInstance(Heap& heap, std::uint32_t classId) {
    const ClassMeta* cls = findClass(classId);
    if (cls == nullptr) {
        throw VmError(ErrorCode::ClassCast, "unknown class id: " + std::to_string(classId));
    }
    if (cls->totalFields > (std::numeric_limits<std::uint32_t>::max() - sizeof(ObjectHeader)) /
                               sizeof(std::int64_t)) {
        throw VmError(ErrorCode::OutOfMemory, "instance size exceeds supported object size");
    }
    const std::size_t totalSize = sizeof(ObjectHeader) + cls->totalFields * sizeof(std::int64_t);
    void* mem = heap.allocate(totalSize, alignof(ObjectHeader));
    auto* hdr = new (mem) ObjectHeader();
    hdr->kind = ObjKind::Instance;
    hdr->classId = classId;
    hdr->size = static_cast<std::uint32_t>(totalSize);
    hdr->marked = false;
    hdr->identityHash = nextHash_++;
    hdr->length = cls->totalFields;
    std::memset(hdr->slots(), 0, cls->totalFields * sizeof(std::int64_t));
    objects_.push_back(hdr);
    liveSet_.insert(hdr);
    return hdr;
}

ObjectHeader* ObjectRegistry::allocateArray(Heap& heap, std::size_t length) {
    if (length > (std::numeric_limits<std::uint32_t>::max() - sizeof(ObjectHeader)) /
                     sizeof(std::int64_t)) {
        throw VmError(ErrorCode::OutOfMemory, "array size exceeds supported object size");
    }
    const std::size_t totalSize = sizeof(ObjectHeader) + length * sizeof(std::int64_t);
    void* mem = heap.allocate(totalSize, alignof(ObjectHeader));
    auto* hdr = new (mem) ObjectHeader();
    hdr->kind = ObjKind::Array;
    hdr->classId = 0;
    hdr->size = static_cast<std::uint32_t>(totalSize);
    hdr->marked = false;
    hdr->identityHash = nextHash_++;
    hdr->length = length;
    std::memset(hdr->slots(), 0, length * sizeof(std::int64_t));
    objects_.push_back(hdr);
    liveSet_.insert(hdr);
    return hdr;
}

ObjectHeader* ObjectRegistry::internString(Heap& heap, const std::string& text) {
    auto it = interned_.find(text);
    if (it != interned_.end()) {
        return it->second;
    }
    if (text.size() >= std::numeric_limits<std::uint32_t>::max() - sizeof(ObjectHeader)) {
        throw VmError(ErrorCode::OutOfMemory, "string size exceeds supported object size");
    }
    const std::size_t totalSize = sizeof(ObjectHeader) + text.size() + 1;
    void* mem = heap.allocate(totalSize, alignof(ObjectHeader));
    auto* hdr = new (mem) ObjectHeader();
    hdr->kind = ObjKind::String;
    hdr->classId = 0;
    hdr->size = static_cast<std::uint32_t>(totalSize);
    hdr->marked = false;
    hdr->identityHash = nextHash_++;
    hdr->length = text.size();
    std::memcpy(hdr->chars(), text.data(), text.size());
    hdr->chars()[text.size()] = '\0';
    objects_.push_back(hdr);
    liveSet_.insert(hdr);
    interned_[text] = hdr;
    return hdr;
}

ObjectHeader* ObjectRegistry::asObject(std::int64_t ref) const {
    if (ref == 0) {
        throw VmError(ErrorCode::NullReference, "null reference dereference");
    }
    auto* ptr = reinterpret_cast<ObjectHeader*>(static_cast<std::uintptr_t>(ref));
    if (!liveSet_.count(ptr)) {
        throw VmError(ErrorCode::NullReference, "invalid or freed object reference");
    }
    return ptr;
}

bool ObjectRegistry::isLiveObject(std::int64_t ref) const noexcept {
    if (ref == 0) return false;
    auto* ptr = reinterpret_cast<const ObjectHeader*>(static_cast<std::uintptr_t>(ref));
    return liveSet_.count(ptr) > 0;
}

void ObjectRegistry::clear() noexcept {
    classes_.clear();
    classByName_.clear();
    objects_.clear();
    liveSet_.clear();
    interned_.clear();
    nextHash_ = 1;
}

} // namespace vm
