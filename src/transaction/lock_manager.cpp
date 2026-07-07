#include "transaction/lock_manager.h"

#include <algorithm>

namespace huadb {

bool LockManager::LockTable(xid_t xid, LockType lock_type, oid_t oid) {
  // important part: 对数据表加锁，成功加锁返回 true，如果数据表已被其他事务加锁，且锁的类型不相容，返回 false
  // 如果本事务已经持有该数据表的锁，根据需要升级锁的类型
  // LAB 3 BEGIN
  auto &table_lock = table_locks_[oid];

  // 如果事务已经持有该表的锁
  if (table_lock.find(xid) != table_lock.end()) {
    LockType existing_lock = table_lock[xid];
    // important part: 如果已持有的锁可以升级
    if (existing_lock != lock_type) {
      LockType upgraded = Upgrade(existing_lock, lock_type);
      if (upgraded != existing_lock) {
        table_lock[xid] = upgraded;
      }
    }
    return true;
  }

  // 检查是否与其他事务的锁相容
  for (const auto &[other_xid, other_lock] : table_lock) {
    if (other_xid != xid && !Compatible(other_lock, lock_type)) {
      return false;
    }
  }

  // 授予锁
  table_lock[xid] = lock_type;
  xid2locks_[xid].insert({oid, std::nullopt});
  return true;
  // LAB 3 END
}

bool LockManager::LockRow(xid_t xid, LockType lock_type, oid_t oid, Rid rid) {
  // important part: 对数据行加锁，成功加锁返回 true，如果数据行已被其他事务加锁，且锁的类型不相容，返回 false
  // 如果本事务已经持有该数据行的锁，根据需要升级锁的类型
  // LAB 3 BEGIN
  auto row_key = std::make_pair(oid, rid);
  auto &row_lock = row_locks_[row_key];

  // 如果事务已经持有该行的锁
  if (row_lock.find(xid) != row_lock.end()) {
    LockType existing_lock = row_lock[xid];
    if (existing_lock != lock_type) {
      LockType upgraded = Upgrade(existing_lock, lock_type);
      if (upgraded != existing_lock) {
        row_lock[xid] = upgraded;
      }
    }
    return true;
  }

  // 检查是否与其他事务的锁相容
  for (const auto &[other_xid, other_lock] : row_lock) {
    if (other_xid != xid && !Compatible(other_lock, lock_type)) {
      return false;
    }
  }

  // 授予锁
  row_lock[xid] = lock_type;
  xid2locks_[xid].insert({oid, rid});
  return true;
  // LAB 3 END
}

void LockManager::ReleaseLocks(xid_t xid) {
  // important part: 释放事务 xid 持有的所有锁
  // LAB 3 BEGIN
  if (xid2locks_.find(xid) == xid2locks_.end()) {
    return;
  }

  for (const auto &[oid, rid_opt] : xid2locks_[xid]) {
    if (rid_opt.has_value()) {
      // 释放行锁
      auto row_key = std::make_pair(oid, rid_opt.value());
      row_locks_[row_key].erase(xid);
      if (row_locks_[row_key].empty()) {
        row_locks_.erase(row_key);
      }
    } else {
      // 释放表锁
      table_locks_[oid].erase(xid);
      if (table_locks_[oid].empty()) {
        table_locks_.erase(oid);
      }
    }
  }
  xid2locks_.erase(xid);
  // LAB 3 END
}

void LockManager::SetDeadLockType(DeadlockType deadlock_type) { deadlock_type_ = deadlock_type; }

// important part: 锁相容性矩阵
bool LockManager::Compatible(LockType type_a, LockType type_b) const {
  // LAB 3 BEGIN
  // 锁相容矩阵:
  //         IS  IX   S   SIX  X
  // IS      1   1    1   1    0
  // IX      1   1    0   0    0
  // S       1   0    1   0    0
  // SIX     1   0    0   0    0
  // X       0   0    0   0    0

  static const bool compat_matrix[5][5] = {
    // IS   IX   S   SIX  X
    {true,  true,  true,  true,  false},  // IS
    {true,  true,  false, false, false},  // IX
    {true,  false, true,  false, false},  // S
    {true,  false, false, false, false},  // SIX
    {false, false, false, false, false}   // X
  };

  int idx_a = static_cast<int>(type_a);
  int idx_b = static_cast<int>(type_b);
  return compat_matrix[idx_a][idx_b];
  // LAB 3 END
}

// important part: 锁升级矩阵
LockType LockManager::Upgrade(LockType self, LockType other) const {
  // LAB 3 BEGIN
  // 锁升级规则:
  // IS + X = X, IS + SIX = SIX, IS + IX = IX, IS + S = S
  // IX + X = X, IX + SIX = SIX, IX + S = SIX, IX + IX = IX
  // S + X = X, S + SIX = SIX, S + IX = SIX, S + S = S
  // SIX + X = X, SIX + SIX = SIX, SIX + IX = SIX, SIX + S = SIX
  // X + anything = X

  if (self == LockType::X || other == LockType::X) {
    return LockType::X;
  }
  if (self == LockType::SIX || other == LockType::SIX) {
    return LockType::SIX;
  }
  if (self == LockType::IX || other == LockType::IX) {
    return LockType::IX;
  }
  if (self == LockType::S || other == LockType::S) {
    return LockType::S;
  }
  return LockType::IS;
  // LAB 3 END
}

}  // namespace huadb
