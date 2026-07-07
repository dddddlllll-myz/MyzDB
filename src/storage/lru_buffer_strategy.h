#pragma once

#include <deque>
#include "storage/buffer_strategy.h"

namespace huadb {

class LRUBufferStrategy : public BufferStrategy {
 public:
  void Access(size_t frame_no) override;
  size_t Evict() override;

 private:
  std::deque<size_t> lru_list_;  // important part: LRU链表，front是最近使用的，back是最久未使用的
};

}  // namespace huadb
