#include "table/table_scan.h"

#include "table/table_page.h"

namespace huadb {

TableScan::TableScan(BufferPool &buffer_pool, std::shared_ptr<Table> table, Rid rid)
    : buffer_pool_(buffer_pool), table_(std::move(table)), rid_(rid) {}

std::shared_ptr<Record> TableScan::GetNextRecord(xid_t xid, IsolationLevel isolation_level, cid_t cid,
                                                 const std::unordered_set<xid_t> &active_xids) {
  // important part: 根据事务隔离级别及活跃事务集合，判断记录是否可见
  // LAB 3 BEGIN

  // important part: 每次调用读取一条记录
  // 读取时更新 rid_ 变量，避免重复读取
  // 扫描结束时，返回空指针
  // 注意处理扫描空表的情况（rid_.page_id_ 为 NULL_PAGE_ID）
  // LAB 1 BEGIN
  // 处理空表情况
  if (rid_.page_id_ == NULL_PAGE_ID) {
    return nullptr;
  }

  while (true) {
    // 获取当前页面
    auto page = buffer_pool_.GetPage(table_->GetDbOid(), table_->GetOid(), rid_.page_id_);
    auto table_page = std::make_shared<TablePage>(page);

    // 如果当前槽号超出页面记录数，移到下一个页面
    if (rid_.slot_id_ >= table_page->GetRecordCount()) {
      pageid_t next_page_id = table_page->GetNextPageId();
      if (next_page_id == NULL_PAGE_ID) {
        // 扫描结束
        rid_.page_id_ = NULL_PAGE_ID;
        return nullptr;
      }
      rid_.page_id_ = next_page_id;
      rid_.slot_id_ = 0;
      continue;
    }

    // 获取记录
    Rid current_rid{rid_.page_id_, rid_.slot_id_};
    auto record = table_page->GetRecord(current_rid, table_->GetColumnList());

    // 移动到下一个槽号
    rid_.slot_id_++;

    // important part: 如果记录不为空，进行可见性判断
    if (record != nullptr) {
      // important part: MVCC可见性判断
      // 规则:
      // 1. 如果xmin等于当前事务，该记录是当前事务创建的，可见
      // 2. 如果xmin在active_xids中，说明创建者未提交，不可见
      // 3. 如果记录已删除(xmax有效):
      //    - 如果xmax等于当前事务，说明是当前事务删除的，对当前事务不可见（但这是DELETE操作自己的扫描，应该可见）
      //    - 如果xmax在active_xids中，说明删除者未提交，删除无效
      //    - 否则，删除已提交，记录不可见

      bool visible = true;
      xid_t xmin = record->GetXmin();
      xid_t xmax = record->GetXmax();

      // 检查xmin
      if (xmin == xid) {
        // 当前事务创建的
        visible = true;
      } else if (active_xids.find(xmin) != active_xids.end()) {
        // 创建者未提交
        visible = false;
      } else {
        // 创建者已提交，可见
        visible = true;
      }

      // 如果已经删除，检查删除者
      if (visible && record->IsDeleted() && xmax != NULL_XID) {
        if (xmax == xid) {
          // 当前事务删除的，对当前事务不可见（但这里可能需要区分DELETE和普通SELECT）
          // 对于SELECT来说，如果是自己删除的，应该当作不存在
          visible = false;
        } else if (active_xids.find(xmax) != active_xids.end()) {
          // 删除者未提交，删除无效
          visible = true;
        } else {
          // 删除者已提交，记录不可见
          visible = false;
        }
      }

      if (visible) {
        record->SetRid(current_rid);
        return record;
      }
      // 否则继续循环读取下一条记录
      continue;
    }
  }
  // LAB 1 END
}

}  // namespace huadb
