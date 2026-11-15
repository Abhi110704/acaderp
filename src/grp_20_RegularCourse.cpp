// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_RegularCourse.h"

#include "grp_20_Grade.h"

namespace acaderp {

CourseType RegularCourse::type() const noexcept { return CourseType::Regular; }

bool RegularCourse::accepts(const std::string& symbol) const noexcept {
  return symbol == "A" || symbol == "A-" || symbol == "B" || symbol == "B-" ||
         symbol == "C" || symbol == "C-" || symbol == "D" || symbol == "E" ||
         symbol == "F" || symbol == "I";
}

bool RegularCourse::counts_in_gpa(const std::string& symbol, ThesisState) const noexcept {
  return !symbol.empty() && symbol != "I";
}

bool RegularCourse::earns_credits(const std::string& symbol, ThesisState) const noexcept {
  return grade_rank(symbol) >= grade_rank("D");
}

}  // namespace acaderp
