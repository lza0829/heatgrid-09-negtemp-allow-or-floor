#include "heatgrid/boundary.hpp"
#include "heatgrid/error_metric.hpp"
#include "heatgrid/grid.hpp"
#include "heatgrid/neg_policy.hpp"
#include "heatgrid/source_term.hpp"
#include "heatgrid/stepper.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace heatgrid;

static GridSpec load_spec(const std::string& path) {
  GridSpec s;
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot open spec: " + path);
  std::string key;
  while (in >> key) {
    if (key == "nx") in >> s.nx;
    else if (key == "ny") in >> s.ny;
    else if (key == "dx") in >> s.dx;
    else if (key == "dy") in >> s.dy;
    else if (key == "alpha") in >> s.alpha;
    else if (key == "dt") in >> s.dt;
    else if (key == "steps") in >> s.steps;
  }
  return s;
}

int main(int argc, char** argv) {
  try {
    if (argc < 6) {
      std::cerr << "usage: heat_solve <spec> <boundary> <sources> <reference.csv> "
                   "<out.csv> [err_cap] [neg_policy]\n";
      return 2;
    }
    const std::string spec_path = argv[1];
    const std::string bc_path = argv[2];
    const std::string src_path = argv[3];
    const std::string ref_path = argv[4];
    const std::string out_path = argv[5];
    const double err_cap = argc >= 7 ? std::stod(argv[6]) : 1e-3;
    const std::string cli_policy = argc >= 8 ? argv[7] : "";

    // 权威文件 data/neg_policy.txt 的根由 resolve_neg_policy 从夹具目录向上探测，
    // 兼容 data/fixtures/<case>/ 与 data/fixtures/ 两种布局。
    const std::string fixture_dir =
        std::filesystem::path(spec_path).parent_path().string();
    const NegPolicy policy = resolve_neg_policy(cli_policy, fixture_dir);

    GridSpec spec = load_spec(spec_path);
    BoundarySpec bc = load_boundary(bc_path);
    auto sources = load_sources(src_path);

    Field cur = make_uniform(spec, 0.0);
    apply_boundary(cur, bc);
    Field nxt = cur;

    for (int t = 0; t < spec.steps; ++t) {
      step_explicit(cur, nxt, spec);
      apply_sources(nxt, sources, spec.dt);
      apply_boundary(nxt, bc);
      cur.data.swap(nxt.data);
    }

    // 负温口径在终场唯一一次落刀：之后截面、落表、帽内裁定都只看这个场。
    apply_neg_policy(cur, policy);
    const NegProfile neg_profile = profile_negatives(cur);

    save_csv_field(cur, out_path);
    Field ref = load_csv_field(ref_path, spec.nx, spec.ny);
    SolveReport rep = compare_to_reference(cur, ref, err_cap);

    std::cout << "OK=" << (rep.ok ? 1 : 0) << "\n";
    std::cout << "MAX_ABS_ERR=" << rep.max_abs_err << "\n";
    std::cout << "ERR_CAP=" << rep.err_cap << "\n";
    std::cout << "NEG_POLICY=" << neg_policy_name(policy) << "\n";
    std::cout << "MIN_TEMP=" << neg_profile.min_value << "\n";
    std::cout << "NEG_COUNT=" << neg_profile.neg_count << "\n";
    std::cout << "SUMMARY=" << rep.summary << "\n";
    for (const auto& line : rep.lines) {
      std::cout << "LINE=" << line << "\n";
    }
    return rep.ok ? 0 : 1;
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 3;
  }
}
