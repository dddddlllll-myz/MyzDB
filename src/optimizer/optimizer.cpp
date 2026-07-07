#include "optimizer/optimizer.h"

#include "operators/filter_operator.h"
#include "operators/seqscan_operator.h"
#include "operators/expressions/logic.h"
#include "operators/expressions/column_value.h"
#include "operators/expressions/comparison.h"

namespace huadb {

Optimizer::Optimizer(Catalog &catalog, JoinOrderAlgorithm join_order_algorithm, bool enable_projection_pushdown)
    : catalog_(catalog),
      join_order_algorithm_(join_order_algorithm),
      enable_projection_pushdown_(enable_projection_pushdown) {}

std::shared_ptr<Operator> Optimizer::Optimize(std::shared_ptr<Operator> plan) {
  plan = SplitPredicates(plan);
  plan = PushDown(plan);
  plan = ReorderJoin(plan);
  return plan;
}

std::shared_ptr<Operator> Optimizer::SplitPredicates(std::shared_ptr<Operator> plan) {
  // important part: 分解复合的选择谓词
  // 遍历查询计划树，判断每个节点是否为 Filter 节点
  // 判断 Filter 节点的谓词是否为逻辑表达式 (GetExprType() 是否为 OperatorExpressionType::LOGIC)
  // 以及逻辑表达式是否为 AND 类型 (GetLogicType() 是否为 LogicType::AND)
  // 如果是，将谓词的左右子表达式作为新的 Filter 节点添加到查询计划树中
  // LAB 5 BEGIN

  // 递归处理子节点
  for (auto &child : plan->children_) {
    child = SplitPredicates(child);
  }

  // 如果是Filter节点，检查谓词
  if (plan->GetType() == OperatorType::FILTER) {
    auto filter_op = std::dynamic_pointer_cast<FilterOperator>(plan);
    auto predicate = filter_op->predicate_;

    // 检查是否为AND逻辑表达式
    if (predicate->GetExprType() == OperatorExpressionType::LOGIC) {
      auto logic_expr = std::dynamic_pointer_cast<Logic>(predicate);
      if (logic_expr && logic_expr->GetLogicType() == LogicType::AND) {
        // important part: 将AND的两边作为新的Filter下推
        auto left_pred = logic_expr->children_[0];
        auto right_pred = logic_expr->children_[1];

        // 保留当前Filter但使用右边谓词
        filter_op->predicate_ = right_pred;

        // 在当前Filter下添加新的Filter（左边谓词）
        auto left_filter = std::make_shared<FilterOperator>(
            plan->column_list_, plan->children_[0], left_pred);
        plan->children_[0] = left_filter;
      }
    }
  }

  return plan;
  // LAB 5 END
}

std::shared_ptr<Operator> Optimizer::PushDown(std::shared_ptr<Operator> plan) {
  switch (plan->GetType()) {
    case OperatorType::FILTER:
      return PushDownFilter(std::move(plan));
    case OperatorType::PROJECTION:
      return PushDownProjection(std::move(plan));
    case OperatorType::NESTEDLOOP:
      return PushDownJoin(std::move(plan));
    case OperatorType::SEQSCAN:
      return PushDownSeqScan(std::move(plan));
    default: {
      for (auto &child : plan->children_) {
        child = SplitPredicates(child);
      }
      return plan;
    }
  }
}

std::shared_ptr<Operator> Optimizer::PushDownFilter(std::shared_ptr<Operator> plan) {
  // important part: 将 plan 转为 FilterOperator 类型
  // 判断谓词（FilterOperator 的 predicate_ 字段）是否为 Comparison 类型
  // 如果是ColumnValue和ColumnValue的比较，则是连接谓词；否则是普通谓词
  // 可以将谓词存储到成员变量中，在遍历下层节点时使用
  // 遍历结束后，根据谓词是否被成功下推，来决定Filter节点是否还需保留
  // LAB 5 BEGIN

  auto filter_op = std::dynamic_pointer_cast<FilterOperator>(plan);
  auto predicate = filter_op->predicate_;

  // 判断是否为连接谓词（两个ColumnValue的比较）
  bool is_join_pred = false;
  if (predicate->GetExprType() == OperatorExpressionType::COMPARISON) {
    auto left = predicate->children_[0];
    auto right = predicate->children_[1];
    if (left && right &&
        left->GetExprType() == OperatorExpressionType::COLUMN_VALUE &&
        right->GetExprType() == OperatorExpressionType::COLUMN_VALUE) {
      is_join_pred = true;
    }
  }

  // 分类存储谓词
  if (is_join_pred) {
    join_conditions_.push_back(predicate);
  } else {
    predicates_.push_back(predicate);
  }

  // 递归下推
  plan->children_[0] = PushDown(plan->children_[0]);

  return plan;
  // LAB 5 END
}

std::shared_ptr<Operator> Optimizer::PushDownProjection(std::shared_ptr<Operator> plan) {
  // important part: 投影下推
  // LAB 5 ADVANCED BEGIN
  plan->children_[0] = PushDown(plan->children_[0]);
  return plan;
}

std::shared_ptr<Operator> Optimizer::PushDownJoin(std::shared_ptr<Operator> plan) {
  // important part: ColumnValue 的 name_ 字段为 "table_name.column_name" 的形式
  // 判断当前查询计划树的连接谓词是否使用当前 NestedLoopJoin 节点涉及到的列
  // 如果是，将连接谓词添加到当前的 NestedLoopJoin 节点的 join_condition_ 中
  // LAB 5 BEGIN
  for (auto &child : plan->children_) {
    child = PushDown(child);
  }
  return plan;
}

std::shared_ptr<Operator> Optimizer::PushDownSeqScan(std::shared_ptr<Operator> plan) {
  // important part: ColumnValue 的 name_ 字段为 "table_name.column_name" 的形式
  // 根据 table_name 与 SeqScanOperator 的 GetTableNameOrAlias 判断谓词是否匹配当前 SeqScan 节点的表
  // 如果匹配，在此扫描节点上方添加 Filter 节点，并将其作为返回值
  // LAB 5 BEGIN

  auto seqscan_op = std::dynamic_pointer_cast<SeqScanOperator>(plan);
  std::string table_name = seqscan_op->GetTableNameOrAlias();

  // 检查是否有匹配的谓词
  std::vector<std::shared_ptr<OperatorExpression>> matched_preds;

  for (auto it = predicates_.begin(); it != predicates_.end(); ) {
    auto pred = *it;
    // 检查谓词是否引用了该表
    bool match = false;
    if (pred->GetExprType() == OperatorExpressionType::COLUMN_VALUE) {
      // 单列谓词
      auto col_val = std::dynamic_pointer_cast<ColumnValue>(pred);
      std::string col_name = col_val->name_;
      size_t dot_pos = col_name.find('.');
      if (dot_pos != std::string::npos) {
        std::string pred_table = col_name.substr(0, dot_pos);
        if (pred_table == table_name) {
          match = true;
        }
      }
    } else if (pred->GetExprType() == OperatorExpressionType::COMPARISON) {
      // 比较谓词 - 检查左右操作数
      for (const auto &child : pred->children_) {
        if (child && child->GetExprType() == OperatorExpressionType::COLUMN_VALUE) {
          auto col_val = std::dynamic_pointer_cast<ColumnValue>(child);
          std::string col_name = col_val->name_;
          size_t dot_pos = col_name.find('.');
          if (dot_pos != std::string::npos) {
            std::string pred_table = col_name.substr(0, dot_pos);
            if (pred_table == table_name) {
              match = true;
              break;
            }
          }
        }
      }
    }

    if (match) {
      matched_preds.push_back(pred);
      it = predicates_.erase(it);
    } else {
      ++it;
    }
  }

  // 如果有匹配的谓词，创建Filter节点
  if (!matched_preds.empty()) {
    // 合并所有匹配的谓词为AND
    std::shared_ptr<OperatorExpression> combined_pred = matched_preds[0];
    for (size_t i = 1; i < matched_preds.size(); i++) {
      combined_pred = std::make_shared<Logic>(
          LogicType::AND, combined_pred, matched_preds[i]);
    }

    auto filter_op = std::make_shared<FilterOperator>(
        plan->column_list_, plan, combined_pred);
    return filter_op;
  }

  return plan;
  // LAB 5 END
}

std::shared_ptr<Operator> Optimizer::ReorderJoin(std::shared_ptr<Operator> plan) {
  // important part: 通过 catalog_.GetCardinality 和 catalog_.GetDistinct 从系统表中读取表和列的元信息
  // 可根据 join_order_algorithm_ 变量的值选择不同的连接顺序选择算法，默认为 None，表示不进行连接顺序优化
  // LAB 5 BEGIN
  // 简单的实现：不做连接顺序优化，直接返回原计划
  return plan;
  // LAB 5 END
}

}  // namespace huadb
