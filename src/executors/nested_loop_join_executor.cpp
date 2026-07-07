#include "executors/nested_loop_join_executor.h"

namespace huadb {

NestedLoopJoinExecutor::NestedLoopJoinExecutor(ExecutorContext &context,
                                               std::shared_ptr<const NestedLoopJoinOperator> plan,
                                               std::shared_ptr<Executor> left, std::shared_ptr<Executor> right)
    : Executor(context, {std::move(left), std::move(right)}), plan_(std::move(plan)) {}

void NestedLoopJoinExecutor::Init() {
  children_[0]->Init();
  children_[1]->Init();
}

std::shared_ptr<Record> NestedLoopJoinExecutor::Next() {
  // important part: 从 NestedLoopJoinOperator 中获取连接条件
  // 使用 OperatorExpression 的 EvaluateJoin 函数判断是否满足 join 条件
  // 使用 Record 的 Append 函数进行记录的连接
  // LAB 4 BEGIN
  static std::shared_ptr<Record> left_record;
  static std::shared_ptr<Record> result_record;
  static bool has_result = false;

  while (true) {
    // 如果有未返回的结果，直接返回
    if (has_result && result_record != nullptr) {
      has_result = false;
      return result_record;
    }

    // 获取左表记录
    if (left_record == nullptr) {
      left_record = children_[0]->Next();
      if (left_record == nullptr) {
        return nullptr;
      }
    }

    // 遍历右表记录，查找匹配
    while (auto right_record = children_[1]->Next()) {
      // 使用 EvaluateJoin 检查连接条件
      Value join_result = plan_->join_condition_->EvaluateJoin(left_record, right_record);
      if (!join_result.IsNull() && join_result.GetValue<bool>()) {
        // 满足连接条件，合并记录
        result_record = std::make_shared<Record>(left_record->GetValues());
        result_record->Append(*right_record);
        has_result = true;
        break;
      }
    }

    // 如果右表遍历完，没有找到匹配，取下一条左表记录
    if (!has_result) {
      left_record = children_[0]->Next();
      children_[1]->Init();  // 重置右表扫描
    } else {
      // 找到了匹配，返回结果
      has_result = false;
      return result_record;
    }
  }
  // LAB 4 END
}

}  // namespace huadb
