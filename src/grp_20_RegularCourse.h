// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include "grp_20_Course.h"

namespace acaderp {

class RegularCourse final : public Course {
 public:
  using Course::Course;
  CourseType type() const noexcept override;
  bool accepts(const std::string& symbol) const noexcept override;
  bool counts_in_gpa(const std::string& symbol, ThesisState state) const noexcept override;
  bool earns_credits(const std::string& symbol, ThesisState state) const noexcept override;
};

}  // namespace acaderp
