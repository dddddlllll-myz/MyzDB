#include "table/table_page.h"

#include <sstream>

namespace huadb {

TablePage::TablePage(std::shared_ptr<Page> page) : page_(page) {
  page_data_ = page->GetData();
  db_size_t offset = 0;
  page_lsn_ = reinterpret_cast<lsn_t *>(page_data_);
  offset += sizeof(lsn_t);
  next_page_id_ = reinterpret_cast<pageid_t *>(page_data_ + offset);
  offset += sizeof(pageid_t);
  lower_ = reinterpret_cast<db_size_t *>(page_data_ + offset);
  offset += sizeof(db_size_t);
  upper_ = reinterpret_cast<db_size_t *>(page_data_ + offset);
  offset += sizeof(db_size_t);
  assert(offset == PAGE_HEADER_SIZE);
  slots_ = reinterpret_cast<Slot *>(page_data_ + PAGE_HEADER_SIZE);
}

void TablePage::Init() {
  *page_lsn_ = 0;
  *next_page_id_ = NULL_PAGE_ID;
  *lower_ = PAGE_HEADER_SIZE;
  *upper_ = DB_PAGE_SIZE;
  page_->SetDirty();
}

slotid_t TablePage::InsertRecord(std::shared_ptr<Record> record, xid_t xid, cid_t cid) {
  // important part: 在记录头添加事务信息（xid 和 cid）
  // LAB 3 BEGIN

  // 维护 lower 和 upper 指针
  // 设置 slots 数组
  // 将 record 写入 page data
  // 将 page 标记为 dirty
  // LAB 1 BEGIN
  // important part: 计算新记录的大小和位置
  db_size_t record_size = record->GetSize();
  slotid_t slot_id = GetRecordCount();

  // 如果页面空间不足，返回无效
  if (GetFreeSpaceSize() < record_size + sizeof(Slot)) {
    return 0;
  }

  // important part: 设置slot信息
  slots_[slot_id].offset_ = *upper_ - record_size;
  slots_[slot_id].size_ = record_size;

  // important part: 更新上下界指针
  *lower_ += sizeof(Slot);
  *upper_ -= record_size;

  // important part: 序列化记录到页面数据（记录头包含xmin,xmax,cid）
  record->SerializeTo(page_data_ + slots_[slot_id].offset_);
  // LAB 1 END

  // important part: 在记录头设置事务信息
  // 注意：序列化后的记录头在 page_data_ 中，需要修改
  RecordHeader *header = reinterpret_cast<RecordHeader *>(page_data_ + slots_[slot_id].offset_);
  header->xmin_ = xid;
  header->cid_ = cid;
  // LAB 3 END

  // 标记页面为脏
  page_->SetDirty();

  return slot_id;
}

void TablePage::DeleteRecord(slotid_t slot_id, xid_t xid) {
  // 更改实验 1 的实现，改为通过 xid 标记删除
  // LAB 3 BEGIN

  // important part: 将 slot_id 对应的 record 标记为删除
  // 可使用 Record::DeserializeHeaderFrom 函数读取记录头
  // LAB 1 BEGIN
  RecordHeader header;
  header.DeserializeFrom(page_data_ + slots_[slot_id].offset_);
  header.deleted_ = true;
  // important part: 设置删除事务ID
  header.xmax_ = xid;
  // important part: 将修改后的记录头写回
  header.SerializeTo(page_data_ + slots_[slot_id].offset_);

  // 标记页面为脏
  page_->SetDirty();
  // LAB 1 END
  // LAB 3 END
}

void TablePage::UpdateRecordInPlace(const Record &record, slotid_t slot_id) {
  record.SerializeTo(page_data_ + slots_[slot_id].offset_);
  page_->SetDirty();
}

std::shared_ptr<Record> TablePage::GetRecord(Rid rid, const ColumnList &column_list) {
  // important part: 根据 slot_id 获取 record
  // 新建 record 并设置 rid
  // LAB 1 BEGIN
  if (rid.slot_id_ >= GetRecordCount()) {
    return nullptr;
  }

  auto record = std::make_shared<Record>();
  record->DeserializeFrom(page_data_ + slots_[rid.slot_id_].offset_, column_list);
  record->SetRid(rid);
  return record;
  // LAB 1 END
}

void TablePage::UndoDeleteRecord(slotid_t slot_id) {
  // 修改 undo delete 的逻辑
  // LAB 3 BEGIN

  // important part: 清除记录的删除标记
  // 将页面设为 dirty
  // LAB 2 BEGIN
  RecordHeader header;
  header.DeserializeFrom(page_data_ + slots_[slot_id].offset_);
  header.deleted_ = false;
  header.SerializeTo(page_data_ + slots_[slot_id].offset_);
  page_->SetDirty();
  // LAB 2 END
}

void TablePage::RedoInsertRecord(slotid_t slot_id, char *raw_record, db_size_t page_offset, db_size_t record_size) {
  // important part: 将 raw_record 写入 page data
  // 注意维护 lower 和 upper 指针，以及 slots 数组
  // 将页面设为 dirty
  // LAB 2 BEGIN
  // important part: 写入记录数据
  memcpy(page_data_ + page_offset, raw_record, record_size);
  // 标记页面为脏
  page_->SetDirty();
  // LAB 2 END
}

db_size_t TablePage::GetRecordCount() const { return (*lower_ - PAGE_HEADER_SIZE) / sizeof(Slot); }

lsn_t TablePage::GetPageLSN() const { return *page_lsn_; }

pageid_t TablePage::GetNextPageId() const { return *next_page_id_; }

db_size_t TablePage::GetLower() const { return *lower_; }

db_size_t TablePage::GetUpper() const { return *upper_; }

db_size_t TablePage::GetFreeSpaceSize() const {
  if (*upper_ < *lower_ + sizeof(Slot)) {
    return 0;
  } else {
    return *upper_ - *lower_ - sizeof(Slot);
  }
}

void TablePage::SetNextPageId(pageid_t page_id) {
  *next_page_id_ = page_id;
  page_->SetDirty();
}

void TablePage::SetPageLSN(lsn_t page_lsn) {
  *page_lsn_ = page_lsn;
  page_->SetDirty();
}

std::string TablePage::ToString() const {
  std::ostringstream oss;
  oss << "TablePage[" << std::endl;
  oss << "  page_lsn: " << *page_lsn_ << std::endl;
  oss << "  next_page_id: " << *next_page_id_ << std::endl;
  oss << "  lower: " << *lower_ << std::endl;
  oss << "  upper: " << *upper_ << std::endl;
  if (*lower_ > *upper_) {
    oss << "\n***Error: lower > upper***" << std::endl;
  }
  oss << "  slots: " << std::endl;
  for (size_t i = 0; i < GetRecordCount(); i++) {
    oss << "    " << i << ": offset " << slots_[i].offset_ << ", size " << slots_[i].size_ << " ";
    if (slots_[i].size_ <= RECORD_HEADER_SIZE) {
      oss << "***Error: record size smaller than header size***" << std::endl;
    } else if (slots_[i].offset_ + RECORD_HEADER_SIZE >= DB_PAGE_SIZE) {
      oss << "***Error: record offset out of page boundary***" << std::endl;
    } else {
      RecordHeader header;
      header.DeserializeFrom(page_data_ + slots_[i].offset_);
      oss << header.ToString() << std::endl;
    }
  }
  oss << "]\n";
  return oss.str();
}

}  // namespace huadb
