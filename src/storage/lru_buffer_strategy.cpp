#include "storage/lru_buffer_strategy.h"

namespace huadb {

// important part: LRU缓存页面访问，将访问的页面移到链表头部
void LRUBufferStrategy::Access(size_t frame_no) {
  // LAB 1 BEGIN
  // 从链表中移除该frame（如果存在），然后插入到头部
  for (auto it = lru_list_.begin(); it != lru_list_.end(); ++it) {
    if (*it == frame_no) {
      lru_list_.erase(it);
      break;
    }
  }
  lru_list_.push_front(frame_no);
  // LAB 1 END
}

// important part: 缓存页面淘汰，返回淘汰的页面在 buffer pool 中的下标
size_t LRUBufferStrategy::Evict() {
  // LAB 1 BEGIN
  // 淘汰最久未使用的页面（链表尾部），返回其下标
  size_t victim = lru_list_.back();
  lru_list_.pop_back();
  return victim;
  // LAB 1 END
}

}  // namespace huadb
