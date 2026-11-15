// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_Grade.h"

#include <algorithm>
#include <unordered_map>
#include <vector>

namespace acaderp {

Grade make_grade(const std::string& symbol) {
  static const std::unordered_map<std::string, int> points = {
      {"A", 10}, {"A-", 9}, {"B", 8}, {"B-", 7}, {"C", 6},
      {"C-", 5}, {"D", 4}, {"E", 2}, {"F", 0}};
  const auto found = points.find(symbol);
  if (found != points.end()) return {symbol, found->second, found->second >= 4, true};
  if (symbol == "I") return {symbol, 0, false, false};
  if (symbol == "S") return {symbol, 0, true, true};
  if (symbol == "X") return {symbol, 0, false, true};
  throw InvalidGradeSymbolException();
}

int grade_rank(const std::string& symbol) {
  static const std::vector<std::string> order = {"F", "E", "D", "C-", "C", "B-", "B", "A-", "A"};
  const auto found = std::find(order.begin(), order.end(), symbol);
  return found == order.end() ? -1 : static_cast<int>(found - order.begin());
}

}  // namespace acaderp
