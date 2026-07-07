#include "executors/aggregate_executor.h"

#include <unordered_map>

namespace huadb {

AggregateExecutor::AggregateExecutor(ExecutorContext &context, std::shared_ptr<const AggregateOperator> plan,
                                     std::shared_ptr<Executor> child)
    : Executor(context, {std::move(child)}), plan_(std::move(plan)) {
  // LAB 4 ADVANCED BEGIN
}

void AggregateExecutor::Init() {
  // LAB 4 ADVANCED BEGIN
}

std::shared_ptr<Record> AggregateExecutor::Next() {
  // important part: 实现聚合操作
  // LAB 4 ADVANCED BEGIN

  static bool initialized = false;
  static std::vector<std::shared_ptr<Record>> results;

  if (!initialized) {
    initialized = true;

    // 如果没有GROUP BY，只有一组聚合结果
    if (plan_->group_bys_.empty()) {
      std::unordered_map<std::string, std::vector<Value>> agg_values;
      std::vector<Value> group_key;

      // 收集所有记录进行聚合
      while (auto record = children_[0]->Next()) {
        // 计算聚合值
        std::vector<Value> agg_result;
        for (size_t i = 0; i < plan_->aggregates_.size(); i++) {
          auto agg_expr = plan_->aggregates_[i];
          auto agg_type = plan_->aggregate_types_[i];
          Value val = agg_expr->Evaluate(record);

          if (agg_type == AggregateType::COUNT_STAR) {
            agg_result.push_back(Value(1));
          } else if (agg_type == AggregateType::COUNT) {
            if (!val.IsNull()) {
              agg_result.push_back(Value(1));
            } else {
              agg_result.push_back(Value(0));
            }
          } else {
            agg_result.push_back(val);
          }
        }
        agg_values[""] = agg_result;
      }

      // 计算最终聚合结果
      std::vector<Value> final_result;
      for (size_t i = 0; i < plan_->aggregates_.size(); i++) {
        auto agg_type = plan_->aggregate_types_[i];
        auto agg_result = agg_values[""];

        switch (agg_type) {
          case AggregateType::COUNT_STAR:
          case AggregateType::COUNT: {
            int32_t count = 0;
            for (const auto &v : agg_result) {
              if (!v.IsNull()) {
                count += v.GetValue<int32_t>();
              }
            }
            final_result.push_back(Value(count));
            break;
          }
          case AggregateType::SUM: {
            int32_t sum = 0;
            for (const auto &v : agg_result) {
              if (!v.IsNull()) {
                sum += v.GetValue<int32_t>();
              }
            }
            final_result.push_back(Value(sum));
            break;
          }
          case AggregateType::AVG: {
            int32_t sum = 0;
            int32_t count = 0;
            for (const auto &v : agg_result) {
              if (!v.IsNull()) {
                sum += v.GetValue<int32_t>();
                count++;
              }
            }
            if (count > 0) {
              final_result.push_back(Value(static_cast<double>(sum) / count));
            } else {
              final_result.push_back(Value());
            }
            break;
          }
          case AggregateType::MIN: {
            int32_t min_val = INT32_MAX;
            for (const auto &v : agg_result) {
              if (!v.IsNull() && v.GetValue<int32_t>() < min_val) {
                min_val = v.GetValue<int32_t>();
              }
            }
            if (min_val != INT32_MAX) {
              final_result.push_back(Value(min_val));
            } else {
              final_result.push_back(Value());
            }
            break;
          }
          case AggregateType::MAX: {
            int32_t max_val = INT32_MIN;
            for (const auto &v : agg_result) {
              if (!v.IsNull() && v.GetValue<int32_t>() > max_val) {
                max_val = v.GetValue<int32_t>();
              }
            }
            if (max_val != INT32_MIN) {
              final_result.push_back(Value(max_val));
            } else {
              final_result.push_back(Value());
            }
            break;
          }
        }
      }
      results.push_back(std::make_shared<Record>(final_result));
    }
  }

  if (results.empty()) {
    return nullptr;
  }
  auto result = results.back();
  results.pop_back();
  return result;
  // LAB 4 ADVANCED END
}

}  // namespace huadb
