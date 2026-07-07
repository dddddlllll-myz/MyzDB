#include "executors/hash_join_executor.h"

#include <unordered_map>

namespace huadb {

HashJoinExecutor::HashJoinExecutor(ExecutorContext &context, std::shared_ptr<const HashJoinOperator> plan,
                                   std::shared_ptr<Executor> left, std::shared_ptr<Executor> right)
    : Executor(context, {std::move(left), std::move(right)}), plan_(std::move(plan)) {}

void HashJoinExecutor::Init() {
  children_[0]->Init();
  children_[1]->Init();
  // LAB 4 ADVANCED BEGIN
}

std::shared_ptr<Record> HashJoinExecutor::Next() {
  // important part: 使用Hash Join实现连接
  // LAB 4 ADVANCED BEGIN

  static std::unordered_map<std::string, std::vector<std::shared_ptr<Record>>> hash_table;
  static std::unordered_map<std::string, std::vector<std::shared_ptr<Record>>::iterator hash_it;
  static size_t result_idx = 0;
  static bool built = false;
  static std::shared_ptr<Record> left_record;

  if (!built) {
    // 遍历左表，建立哈希表
    while ((left_record = children_[0]->Next()) != nullptr) {
      Value key = plan_->left_key_->Evaluate(left_record);
      std::string key_str = key.ToString();
      hash_table[key_str].push_back(left_record);
    }
    built = true;
    children_[1]->Init();  // 重置右表扫描
  }

  // 遍历右表，查找匹配
  while (auto right_record = children_[1]->Next()) {
    Value key = plan_->right_key_->Evaluate(right_record);
    std::string key_str = key.ToString();
    auto it = hash_table.find(key_str);
    if (it != hash_table.end()) {
      // 找到匹配，生成结果
      for (auto &left_rec : it->second) {
        std::vector<Value> values = left_rec->GetValues();
        for (const auto &v : right_record->GetValues()) {
          values.push_back(v);
        }
        return std::make_shared<Record>(values);
      }
    }
  }

  return nullptr;
  // LAB 4 ADVANCED END
}

}  // namespace huadb
