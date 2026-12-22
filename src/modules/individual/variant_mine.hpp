#pragma once
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <regex>
#include <sstream>
#include <string>

namespace TaskVariant {

inline constexpr double MAX_CONTRACT = 1e9;
inline constexpr double MAX_RATE = 1e5;
inline constexpr double MIN_RATE = 0.0001;
inline constexpr double MIN_VOL = 0.1;
inline constexpr double MAX_VOL = 200.0;
inline constexpr double MAX_COST = 50.0;
inline constexpr size_t MAX_BODY = 4096;

struct Input {
    std::map<std::string, double> values;
    std::string error;
};

struct Output {
    int mode = 1;
    double local = 0, risk = 0, cost = 0, net = 0;
    double protection = 0, efficiency = 0, cost_pct = 0;
    double target = 0;
    bool effective = false, capped = false;
};

// Flat JSON object with numeric values and exact ASCII field names.
inline Input parse(const std::string& body) {
    Input in;
    in.error = "invalid numeric JSON object";
    if (body.size() > MAX_BODY) {
        in.error = "request body too large";
        return in;
    }
    const std::regex start(R"(^[ \t\r\n]*\{[ \t\r\n]*)");
    const std::regex entry(
        R"REGEX(^"([a-z_]+)"[ \t\r\n]*:[ \t\r\n]*)REGEX"
        R"REGEX((-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?)REGEX"
        R"REGEX((?:[eE][+-]?[0-9]+)?)[ \t\r\n]*)REGEX");
    const std::regex comma(R"(^,[ \t\r\n]*)");
    const std::regex finish(R"(^\}[ \t\r\n]*$)");
    auto pos = body.cbegin(), end = body.cend();
    std::match_results<std::string::const_iterator> m;
    if (!std::regex_search(pos, end, m, start)) return in;
    pos = m[0].second;
    if (std::regex_match(pos, end, finish)) {
        in.error.clear();
        return in;
    }
    while (true) {
        if (!std::regex_search(pos, end, m, entry)) return in;
        std::string key = m[1].str();
        std::istringstream number(m[2].str());
        number.imbue(std::locale::classic());
        double value = 0;
        if (!(number >> value) || !number.eof()
                || !std::isfinite(value)) {
            in.error = "number out of range";
            return in;
        }
        if (!in.values.emplace(key, value).second) {
            in.error = "duplicate field: " + key;
            return in;
        }
        pos = m[0].second;
        if (std::regex_match(pos, end, finish)) {
            in.error.clear();
            return in;
        }
        if (!std::regex_search(pos, end, m, comma)) return in;
        pos = m[0].second;
    }
}

inline double get(const Input& in, const std::string& key,
                  double fallback = 0) {
    const auto it = in.values.find(key);
    return it == in.values.end() ? fallback : it->second;
}

inline std::string validate(const Input& in) {
    if (!in.error.empty()) return in.error;
    double mode = get(in, "mode", 1);
    if (mode != 1 && mode != 2) return "mode must be 1 or 2";
    const std::string amount = "contract_value_foreign_currency";
    const std::string rate = "current_fx_rate";
    const std::string vol = "forecasted_volatility_percentage";
    const std::string specific = mode == 1
        ? "hedging_cost_percentage" : "target_efficiency_percentage";
    for (const auto& pair : in.values) {
        const auto& k = pair.first;
        if (k != "mode" && k != amount && k != rate
                && k != vol && k != specific)
            return "unexpected field: " + k;
    }
    for (const auto& key : {amount, rate, vol, specific}) {
        if (!in.values.count(key)) return "missing field: " + key;
    }
    double a = get(in, amount), r = get(in, rate);
    double v = get(in, vol), x = get(in, specific);
    if (!(a > 0 && a <= MAX_CONTRACT))
        return "contract value must be in (0, 1e9]";
    if (!(r > MIN_RATE && r <= MAX_RATE))
        return "fx rate must be in (0.0001, 1e5]";
    if (!(v >= MIN_VOL && v <= MAX_VOL))
        return "volatility must be in [0.1, 200]";
    if (mode == 1 && !(x >= 0 && x <= MAX_COST))
        return "hedging cost must be in [0, 50]";
    if (mode == 2 && !(x >= 0 && x <= 100))
        return "target efficiency must be in [0, 100]";
    double local = a * r;
    if (!std::isfinite(local) || local <= 0 ||
            local * (v / 100) <= 0)
        return "contract value too small or out of range";
    return "";
}

inline Output calculateDirect(const Input& in, double cost_pct) {
    Output out;
    double a = get(in, "contract_value_foreign_currency");
    double r = get(in, "current_fx_rate");
    double v = get(in, "forecasted_volatility_percentage");
    out.cost_pct = cost_pct;
    out.local = a * r;
    out.risk = out.local * (v / 100);
    out.cost = out.local * (cost_pct / 100);
    out.net = out.local - out.cost;
    out.protection = out.risk - out.cost;
    // Use percentages to avoid loss of precision for tiny amounts.
    out.efficiency = (1 - cost_pct / v) * 100;
    out.effective = cost_pct < v;
    return out;
}

inline Output calculateInverse(const Input& in) {
    double v = get(in, "forecasted_volatility_percentage");
    double target = get(in, "target_efficiency_percentage");
    double limit = v * (1 - target / 100);
    auto out = calculateDirect(in, std::min(MAX_COST, limit));
    out.mode = 2;
    out.target = target;
    out.capped = limit > MAX_COST;
    return out;
}

inline Output calculate(const Input& in) {
    if (get(in, "mode", 1) == 2) return calculateInverse(in);
    return calculateDirect(in, get(in, "hedging_cost_percentage"));
}

inline std::string to_json(const Output& out) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(15) << std::boolalpha
      << "{\"mode\":" << out.mode
      << ",\"contract_value_local_currency\":" << out.local
      << ",\"maximum_value_at_risk\":" << out.risk
      << ",\"hedging_cost_percentage\":" << out.cost_pct
      << ",\"hedging_cost_local_currency\":" << out.cost
      << ",\"net_value_with_hedging\":" << out.net
      << ",\"net_protection\":" << out.protection
      << ",\"efficiency_percentage\":" << out.efficiency
      << ",\"effective\":" << out.effective;
    if (out.mode == 2) {
        s << ",\"target_efficiency_percentage\":" << out.target
          << ",\"cost_capped\":" << out.capped;
    }
    s << "}";
    return s.str();
}

} // namespace TaskVariant
