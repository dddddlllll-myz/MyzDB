#include "executors/orderby_executor.h"

#include <algorithm>

namespace huadb {

OrderByExecutor::OrderByExecutor(ExecutorContext &context, std::shared_ptr<const OrderByOperator> plan,
                                 std::shared_ptr<Executor> child)
    : Executor(context, {std::move(child)}), plan_(std::move(plan)) {}

void OrderByExecutor::Init() { children_[0]->Init(); }

std::shared_ptr<Record> OrderByExecutor::Next() {
  // important part: 收集所有记录并排序
  // 可以使用 STL 的 sort 函数
  // 通过 OperatorExpression 的 Evaluate 函数获取 Value 的值
  // 通过 Value 的 Less, Equal, Greater 函数比较 Value 的值
  // LAB 4 BEGIN

  static std::vector<std::shared_ptr<Record>> records;
  static size_t cursor = 0;
  static bool initialized = false;

  if (!initialized) {
    // 收集所有记录
    while (auto record = children_[0]->Next()) {
      records.push_back(record);
    }
    initialized = true;

    // important part: 排序
    std::sort(records.begin(), records.end(), [this](const std::shared_ptr<Record> &a, const std::shared_ptr<Record> &b) {
      for (const auto &[order_type, expr] : plan_->order_bys_) {
        Value val_a = expr->Evaluate(a);
        Value val_b = expr->Evaluate(b);
        if (val_a.IsNull() && val_b.IsNull()) {
          continue;
        }
        if (val_a.IsNull()) {
          return order_type == OrderByType::ASC;
        }
        if (val_b.IsNull()) {
          return order_type == OrderByType::DESC;
        }
        if (val_a.Less(val_b)) {
          return order_type == OrderByType::ASC;
        }
        if (val_b.Less(val_a)) {
          return order_type == OrderByType::DESC;
        }
      }
      return false;
    });
  }

  if (cursor >= records.size()) {
    return nullptr;
  }
  return records[cursor++];
  // LAB 4 END
}

}  // namespace huadb
