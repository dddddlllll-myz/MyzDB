#include "executors/lock_rows_executor.h"

#include "binder/statements/select_statement.h"

namespace huadb {

LockRowsExecutor::LockRowsExecutor(ExecutorContext &context, std::shared_ptr<const LockRowsOperator> plan,
                                   std::shared_ptr<Executor> child)
    : Executor(context, {std::move(child)}), plan_(std::move(plan)) {}

void LockRowsExecutor::Init() { children_[0]->Init(); }

std::shared_ptr<Record> LockRowsExecutor::Next() {
  auto record = children_[0]->Next();
  if (record == nullptr) {
    return nullptr;
  }
  // important part: 根据 plan_ 的 lock type 获取正确的锁
  // SELECT ... FOR UPDATE -> X锁
  // SELECT ... LOCK IN SHARE MODE -> S锁
  // SELECT ... (no lock) -> NOLOCK
  // 加锁失败时抛出异常
  // LAB 3 BEGIN
  LockType lock_type;
  switch (plan_->GetLockType()) {
    case SelectLockType::UPDATE:
      lock_type = LockType::X;
      break;
    case SelectLockType::SHARE:
      lock_type = LockType::S;
      break;
    case SelectLockType::NOLOCK:
      return record;
    default:
      return record;
  }

  if (!context_.GetLockManager().LockRow(context_.GetXid(), lock_type, plan_->GetOid(), record->GetRid())) {
    throw DbException("Failed to lock row");
  }

  return record;
}

}  // namespace huadb
