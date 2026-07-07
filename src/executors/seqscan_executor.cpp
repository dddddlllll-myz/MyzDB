#include "executors/seqscan_executor.h"

namespace huadb {

SeqScanExecutor::SeqScanExecutor(ExecutorContext &context, std::shared_ptr<const SeqScanOperator> plan)
    : Executor(context, {}), plan_(std::move(plan)) {}

void SeqScanExecutor::Init() {
  auto table = context_.GetCatalog().GetTable(plan_->GetTableOid());
  scan_ = std::make_unique<TableScan>(context_.GetBufferPool(), table, Rid{table->GetFirstPageId(), 0});
}

std::shared_ptr<Record> SeqScanExecutor::Next() {
  // important part: 根据隔离级别，获取活跃事务的 xid
  std::unordered_set<xid_t> active_xids;
  if (context_.GetIsolationLevel() == IsolationLevel::REPEATABLE_READ ||
      context_.GetIsolationLevel() == IsolationLevel::SERIALIZABLE) {
    // important part: 获取事务快照
    active_xids = context_.GetTransactionManager().GetSnapshot(context_.GetXid());
  } else {
    // READ_COMMITTED: 获取当前活跃事务
    active_xids = context_.GetTransactionManager().GetActiveTransactions();
  }

  // important part: 获取表级锁
  // 根据隔离级别决定锁类型：SERIALIZABLE需要X锁，其他需要IS锁
  if (context_.GetIsolationLevel() == IsolationLevel::SERIALIZABLE) {
    if (!context_.GetLockManager().LockTable(context_.GetXid(), LockType::S, plan_->GetTableOid())) {
      throw DbException("Failed to lock table for serializable scan");
    }
  } else {
    if (!context_.GetLockManager().LockTable(context_.GetXid(), LockType::IS, plan_->GetTableOid())) {
      throw DbException("Failed to lock table for scan");
    }
  }

  // LAB 3 BEGIN
  return scan_->GetNextRecord(context_.GetXid(), context_.GetIsolationLevel(), context_.GetCid(), active_xids);
}

}  // namespace huadb
