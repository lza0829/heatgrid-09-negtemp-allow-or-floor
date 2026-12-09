#include "heatgrid/neg_policy.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace heatgrid {

namespace {

std::string trim(const std::string& s) {
  std::size_t begin = 0;
  while (begin < s.size() &&
         std::isspace(static_cast<unsigned char>(s[begin]))) {
    ++begin;
  }
  std::size_t end = s.size();
  while (end > begin &&
         std::isspace(static_cast<unsigned char>(s[end - 1]))) {
    --end;
  }
  return s.substr(begin, end - begin);
}

std::string lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return s;
}

}  // namespace

NegPolicy parse_neg_policy(const std::string& raw_token) {
  const std::string token = lower(trim(raw_token));
  if (token == "neg_keep" || token == "keep" || token == "负" ||
      token == "neg-keep" || token == "keep_negative") {
    return NegPolicy::Keep;
  }
  if (token == "neg_floor" || token == "floor" || token == "零" ||
      token == "neg-floor" || token == "clamp_zero" || token == "zero") {
    return NegPolicy::Floor;
  }
  throw std::runtime_error("unknown negative-temperature policy: " + raw_token);
}

const char* neg_policy_name(NegPolicy policy) {
  return policy == NegPolicy::Floor ? "neg_floor" : "neg_keep";
}

NegPolicy resolve_neg_policy(const std::string& cli_arg,
                             const std::string& root_dir) {
  // 1) 命令行显式口径最高优先
  if (!trim(cli_arg).empty()) {
    return parse_neg_policy(cli_arg);
  }
  // 2) 环境变量
  if (const char* env = std::getenv("HEATGRID_NEG_POLICY")) {
    if (std::string(env).find_first_not_of(" \t\r\n") != std::string::npos) {
      return parse_neg_policy(env);
    }
  }
  // 3) 根目录权威文件 data/neg_policy.txt。
  //    先信传入根；找不到再从根向上最多探测两级，兼容顶层/嵌套两种夹具布局。
  namespace fs = std::filesystem;
  fs::path candidates[3] = {
      fs::path(root_dir),
      fs::path(root_dir).parent_path(),
      fs::path(root_dir).parent_path().parent_path(),
  };
  for (const fs::path& base : candidates) {
    if (base.empty()) continue;
    const fs::path authority = base / "data" / "neg_policy.txt";
    std::ifstream in(authority);
    if (!in) continue;
    std::string line;
    while (std::getline(in, line)) {
      std::string t = trim(line);
      if (t.empty() || t[0] == '#') continue;
      // 文件允许写 "policy neg_keep" 或裸 "neg_keep"
      std::stringstream ss(t);
      std::string first;
      ss >> first;
      if (first == "policy" || first == "neg_policy") {
        ss >> first;
      }
      return parse_neg_policy(first);
    }
  }
  // 4) 缺省保留真实负样点
  return NegPolicy::Keep;
}

double apply_neg_floor(double value, NegPolicy policy) {
  if (policy == NegPolicy::Floor && value < 0.0) {
    return 0.0;
  }
  return value;
}

void apply_neg_policy(Field& f, NegPolicy policy) {
  if (policy == NegPolicy::Keep) return;
  for (double& v : f.data) {
    if (v < 0.0) v = 0.0;
  }
}

NegProfile profile_negatives(const Field& f) {
  NegProfile p;
  p.min_value = f.data.empty() ? 0.0 : f.data.front();
  for (double v : f.data) {
    if (v < p.min_value) p.min_value = v;
    if (v < 0.0) ++p.neg_count;
  }
  return p;
}

}  // namespace heatgrid
