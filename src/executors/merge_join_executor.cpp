#include "executors/merge_join_executor.h"

namespace huadb {

MergeJoinExecutor::MergeJoinExecutor(ExecutorContext &context, std::shared_ptr<const MergeJoinOperator> plan,
                                     std::shared_ptr<Executor> left, std::shared_ptr<Executor> right)
    : Executor(context, {std::move(left), std::move(right)}), plan_(std::move(plan)) {}

void MergeJoinExecutor::Init() {
  children_[0]->Init();
  children_[1]->Init();
}

std::shared_ptr<Record> MergeJoinExecutor::Next() {
  // important part: Merge Join实现（假设输入已按连接键排序）
  // LAB 4 BEGIN
  static std::shared_ptr<Record> left_record;
  static std::shared_ptr<Record> right_record;

  if (left_record == nullptr) {
    left_record = children_[0]->Next();
  }
  if (right_record == nullptr) {
    right_record = children_[1]->Next();
  }

  while (left_record != nullptr && right_record != nullptr) {
    Value left_key = plan_->left_key_->Evaluate(left_record);
    Value right_key = plan_->right_key_->Evaluate(right_record);

    if (left_key.Less(right_key)) {
      left_record = children_[0]->Next();
    } else if (right_key.Less(left_key)) {
      right_record = children_[1]->Next();
    } else {
      // 匹配，生成结果
      std::vector<Value> values = left_record->GetValues();
      for (const auto &v : right_record->GetValues()) {
        values.push_back(v);
      }
      right_record = children_[1]->Next();
      return std::make_shared<Record>(values);
    }
  }

  return nullptr;
  // LAB 4 END
}

}  // namespace huadb
