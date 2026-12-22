#pragma once
#include "variant_mine.hpp"
#include <utility>
#include <vector>

// Windows SDK may define the legacy macro near; keep the test helper portable.
#ifdef near
#undef near
#endif

namespace TaskVariant {

inline bool near(double a, double b) {
    return std::abs(a - b) <= 1e-8 * std::max(1.0, std::abs(b));
}
inline std::string body(double a, double r, double v, double cost,
                 int mode = 1) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(15)
      << "{\"mode\":" << mode
      << ",\"contract_value_foreign_currency\":" << a
      << ",\"current_fx_rate\":" << r
      << ",\"forecasted_volatility_percentage\":" << v
      << (mode == 2 ? ",\"target_efficiency_percentage\":"
                    : ",\"hedging_cost_percentage\":")
      << cost << "}";
    return s.str();
}
inline bool valid(const std::string& b) {
    return validate(parse(b)).empty();
}
inline Output calc(const std::string& b) {
    return calculate(parse(b));
}
inline std::vector<std::pair<std::string, bool>> runTests() {
    std::vector<std::pair<std::string, bool>> tests;
    auto b = body(10000, 90, 10, 2);
    auto o = calc(b);
    tests.emplace_back("control_valid", valid(b));
    tests.emplace_back("control_values", near(o.local,900000)
        && near(o.risk,90000) && near(o.net,882000));
    tests.emplace_back("control_efficiency", near(o.protection,72000)
        && near(o.efficiency,80) && o.effective);
    auto rev = calc(body(10000,90,10,75,2));
    tests.emplace_back("inverse", near(rev.cost_pct,2.5)
        && near(rev.efficiency,75) && !rev.capped);
    auto cap = calc(body(10000,90,200,0,2));
    tests.emplace_back("inverse_cap", near(cap.cost_pct,50)
        && near(cap.efficiency,75) && cap.capped);
    tests.emplace_back("inverse_target_100", near(
        calc(body(10000,90,10,100,2)).cost_pct,0));
    tests.emplace_back("zero_cost", near(calc(body(10,90,10,0)).efficiency,100));
    tests.emplace_back("break_even", !calc(body(10,90,10,10)).effective);
    tests.emplace_back("negative_efficiency", near(
        calc(body(10,90,10,20)).efficiency,-100));
    tests.emplace_back("lower_vol", valid(body(1,1,0.1,0)));
    tests.emplace_back("upper_vol_cost", valid(body(1,1,200,50)));
    tests.emplace_back("upper_contract_rate", valid(body(1e9,1e5,10,2)));
    tests.emplace_back("zero_amount", !valid(body(0,90,10,2)));
    tests.emplace_back("large_amount", !valid(body(1e9+1,90,10,2)));
    tests.emplace_back("low_rate", !valid(body(100,0.0001,10,2)));
    tests.emplace_back("large_rate", !valid(body(100,100001,10,2)));
    tests.emplace_back("low_vol", !valid(body(100,90,0.09,2)));
    tests.emplace_back("large_vol", !valid(body(100,90,201,2)));
    tests.emplace_back("negative_cost", !valid(body(100,90,10,-1)));
    tests.emplace_back("large_cost", !valid(body(100,90,10,51)));
    tests.emplace_back("negative_target", !valid(body(100,90,10,-1,2)));
    tests.emplace_back("large_target", !valid(body(100,90,10,101,2)));
    tests.emplace_back("bad_mode", !valid(body(100,90,10,2,3)));
    tests.emplace_back("missing", !valid("{}"));
    tests.emplace_back("wrong_type", !valid("{\"mode\":\"1\"}"));
    tests.emplace_back("bad_json", !valid("{\"mode\":1,}"));
    tests.emplace_back("duplicate", !valid("{\"mode\":1,\"mode\":2}"));
    tests.emplace_back("extra_field", !valid("{\"extra\":1}"));
    tests.emplace_back("overflow", !valid("{\"mode\":1e999}"));
    tests.emplace_back("oversize", !valid(std::string(4097, ' ')));
    tests.emplace_back("trailing_text", !valid("{\"mode\":1}x"));
    tests.emplace_back("default_mode", valid(b.substr(0,1)+b.substr(10)));
    tests.emplace_back("json_result", to_json(o).find(
        "\"efficiency_percentage\":80") != std::string::npos);
    return tests;
}

} // namespace TaskVariant
