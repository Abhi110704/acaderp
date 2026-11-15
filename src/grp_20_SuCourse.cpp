// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_SuCourse.h"

namespace acaderp {

CourseType SuCourse::type() const noexcept { return CourseType::Su; }

bool SuCourse::accepts(const std::string& symbol) const noexcept {
  return symbol == "S" || symbol == "X" || symbol == "I";
}

bool SuCourse::counts_in_gpa(const std::string&, ThesisState) const noexcept { return false; }

bool SuCourse::earns_credits(const std::string& symbol, ThesisState) const noexcept {
  return symbol == "S";
}

}  // namespace acaderp
