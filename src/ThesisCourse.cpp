#include "ThesisCourse.h"

#include "Grade.h"

namespace acaderp {

CourseType ThesisCourse::type() const noexcept { return CourseType::Thesis; }

bool ThesisCourse::accepts(const std::string& symbol) const noexcept {
  return symbol == "S" || symbol == "X";
}

bool ThesisCourse::counts_in_gpa(const std::string&, ThesisState state) const noexcept {
  return state == ThesisState::Final;
}

bool ThesisCourse::earns_credits(const std::string& symbol, ThesisState state) const noexcept {
  return state == ThesisState::Final && grade_rank(symbol) >= grade_rank("D");
}

}  // namespace acaderp
