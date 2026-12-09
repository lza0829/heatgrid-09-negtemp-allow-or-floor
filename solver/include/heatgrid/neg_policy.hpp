#pragma once

#include "heatgrid/types.hpp"

#include <string>

namespace heatgrid {

// 负温对外口径（全局唯一权威）：
//  kKeep  = neg_keep：真实负样点原样交付，不得抬零
//  kFloor = neg_floor：凡算成负的样点对外一律为零
enum class NegPolicy {
  Keep,
  Floor,
};

// 解析口径名：neg_keep/keep/负 -> Keep；neg_floor/floor/零 -> Floor。
// 无法识别时抛异常，避免静默落到另一套口径。
NegPolicy parse_neg_policy(const std::string& token);

// 口径规范名，写进输出与日志，便于并表核对。
const char* neg_policy_name(NegPolicy policy);

// 权威解析顺序：命令行显式参数优先，其次 HEATGRID_NEG_POLICY 环境变量，
// 最后读根目录权威文件 data/neg_policy.txt；都缺省回落到 neg_keep。
// root_dir 为工程根（fixtures 的上两级）。
NegPolicy resolve_neg_policy(const std::string& cli_arg,
                             const std::string& root_dir);

// 按口径规整一个样点：Floor 时负值抬零，Keep 时原样返回。
double apply_neg_floor(double value, NegPolicy policy);

// 对整场执行口径规整（就地）。
void apply_neg_policy(Field& f, NegPolicy policy);

// 截面最低温与负点个数（规整后的对外场统计）。
struct NegProfile {
  double min_value{0.0};
  int neg_count{0};  // 严格小于零的样点数
};
NegProfile profile_negatives(const Field& f);

}  // namespace heatgrid
