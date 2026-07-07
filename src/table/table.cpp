#include "table/table.h"

#include "table/table_page.h"

namespace huadb {

Table::Table(BufferPool &buffer_pool, LogManager &log_manager, oid_t oid, oid_t db_oid, ColumnList column_list,
             bool new_table, bool is_empty)
    : buffer_pool_(buffer_pool),
      log_manager_(log_manager),
      oid_(oid),
      db_oid_(db_oid),
      column_list_(std::move(column_list)) {
  if (new_table || is_empty) {
    first_page_id_ = NULL_PAGE_ID;
  } else {
    first_page_id_ = 0;
  }
}

Rid Table::InsertRecord(std::shared_ptr<Record> record, xid_t xid, cid_t cid, bool write_log) {
  if (record->GetSize() > MAX_RECORD_SIZE) {
    throw DbException("Record size too large: " + std::to_string(record->GetSize()));
  }

  // important part: 当 write_log 参数为 true 时开启写日志功能
  // 在插入记录时增加写 InsertLog 过程
  // 在创建新的页面时增加写 NewPageLog 过程
  // 设置页面的 page lsn
  // LAB 2 BEGIN

  // important part: 使用 buffer_pool_ 获取页面
  // 使用 TablePage 类操作记录页面
  // 遍历表的页面，判断页面是否有足够的空间插入记录，如果没有则通过 buffer_pool_ 创建新页面
  // 如果 first_page_id_ 为 NULL_PAGE_ID，说明表还没有页面，需要创建新页面
  // 创建新页面时需设置前一个页面的 next_page_id，并将新页面初始化
  // 找到空间足够的页面后，通过 TablePage 插入记录
  // 返回插入记录的 rid
  // LAB 1 BEGIN
  pageid_t current_page_id = first_page_id_;
  std::shared_ptr<Page> current_page;
  std::shared_ptr<TablePage> current_table_page;
  bool new_page_created = false;

  // 如果表还没有页面，创建第一个页面
  if (first_page_id_ == NULL_PAGE_ID) {
    current_page = buffer_pool_.NewPage(db_oid_, oid_, 0);
    current_table_page = std::make_shared<TablePage>(current_page);
    current_table_page->Init();
    first_page_id_ = 0;
    new_page_created = true;

    // important part: 写 NewPageLog
    if (write_log) {
      lsn_t lsn = log_manager_.AppendNewPageLog(xid, oid_, NULL_PAGE_ID, 0);
      current_table_page->SetPageLSN(lsn);
    }
  } else {
    current_page = buffer_pool_.GetPage(db_oid_, oid_, current_page_id);
    current_table_page = std::make_shared<TablePage>(current_page);
  }

  // 遍历页面找到有足够空间的页面
  while (current_table_page->GetFreeSpaceSize() < record->GetSize() + sizeof(Slot)) {
    pageid_t next_page_id = current_table_page->GetNextPageId();
    if (next_page_id == NULL_PAGE_ID) {
      // 创建新页面
      pageid_t new_page_id = current_page_id + 1;
      auto new_page = buffer_pool_.NewPage(db_oid_, oid_, new_page_id);
      auto new_table_page = std::make_shared<TablePage>(new_page);
      new_table_page->Init();

      // important part: 写 NewPageLog
      if (write_log) {
        lsn_t lsn = log_manager_.AppendNewPageLog(xid, oid_, current_page_id, new_page_id);
        new_table_page->SetPageLSN(lsn);
      }

      // important part: 将新页面链接到前一个页面
      current_table_page->SetNextPageId(new_page_id);
      current_page_id = new_page_id;
      current_page = new_page;
      current_table_page = new_table_page;
      new_page_created = true;
    } else {
      // 移动到下一个页面
      current_page_id = next_page_id;
      current_page = buffer_pool_.GetPage(db_oid_, oid_, current_page_id);
      current_table_page = std::make_shared<TablePage>(current_page);
    }
  }

  // 插入记录
  slotid_t slot_id = current_table_page->InsertRecord(record, xid, cid);
  Rid rid{current_page_id, slot_id};

  // important part: 写 InsertLog
  if (write_log) {
    char *record_data = new char[record->GetSize()];
    record->SerializeTo(record_data);
    lsn_t lsn = log_manager_.AppendInsertLog(xid, oid_, rid.page_id_, rid.slot_id_,
        current_table_page->GetLower() + rid.slot_id_ * sizeof(Slot),
        record->GetSize(), record_data);
    current_table_page->SetPageLSN(lsn);
    delete[] record_data;
  }

  return rid;
  // LAB 1 END
  // LAB 2 END
}

void Table::DeleteRecord(const Rid &rid, xid_t xid, bool write_log) {
  // important part: 增加写 DeleteLog 过程
  // 设置页面的 page lsn
  // LAB 2 BEGIN

  // important part: 使用 TablePage 操作页面
  // LAB 1 BEGIN
  auto page = buffer_pool_.GetPage(db_oid_, oid_, rid.page_id_);
  auto table_page = std::make_shared<TablePage>(page);

  // important part: 写 DeleteLog
  if (write_log) {
    lsn_t lsn = log_manager_.AppendDeleteLog(xid, oid_, rid.page_id_, rid.slot_id_);
    table_page->SetPageLSN(lsn);
  }

  table_page->DeleteRecord(rid.slot_id_, xid);
  // LAB 1 END
  // LAB 2 END
}

Rid Table::UpdateRecord(const Rid &rid, xid_t xid, cid_t cid, std::shared_ptr<Record> record, bool write_log) {
  DeleteRecord(rid, xid, write_log);
  return InsertRecord(record, xid, cid, write_log);
}

void Table::UpdateRecordInPlace(const Record &record) {
  auto rid = record.GetRid();
  auto table_page = std::make_unique<TablePage>(buffer_pool_.GetPage(db_oid_, oid_, rid.page_id_));
  table_page->UpdateRecordInPlace(record, rid.slot_id_);
}

pageid_t Table::GetFirstPageId() const { return first_page_id_; }

oid_t Table::GetOid() const { return oid_; }

oid_t Table::GetDbOid() const { return db_oid_; }

const ColumnList &Table::GetColumnList() const { return column_list_; }

}  // namespace huadb
