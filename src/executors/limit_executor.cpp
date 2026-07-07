#include "executors/limit_executor.h"

namespace huadb {

LimitExecutor::LimitExecutor(ExecutorContext &context, std::shared_ptr<const LimitOperator> plan,
                             std::shared_ptr<Executor> child)
    : Executor(context, {std::move(child)}), plan_(std::move(plan)) {}

void LimitExecutor::Init() { children_[0]->Init(); }

std::shared_ptr<Record> LimitExecutor::Next() {
  // important part: 通过 plan_ 获取 limit 语句中的 offset 和 limit 值
  // LAB 4 BEGIN
  uint32_t offset = plan_->limit_offset_.value_or(0);
  uint32_t limit = plan_->limit_count_.value_or(UINT32_MAX);

  // 跳过 offset 条记录
  while (offset > 0) {
    auto record = children_[0]->Next();
    if (record == nullptr) {
      return nullptr;
    }
    offset--;
  }

  // 返回最多 limit 条记录
  if (limit == 0) {
    return nullptr;
  }

  auto record = children_[0]->Next();
  if (record == nullptr) {
    return nullptr;
  }

  limit--;
  if (limit == 0) {
    // 标记已返回足够记录，下次返回nullptr
    plan_->limit_count_ = 0;
  }

  return record;
  // LAB 4 END
}

}  // namespace huadb
