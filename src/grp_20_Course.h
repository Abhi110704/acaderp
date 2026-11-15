// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <string>
#include <vector>

#include "grp_20_AcademicTypes.h"

namespace acaderp {

class Course {
 public:
  Course(std::string code, int credits, Category category,
         std::vector<Prerequisite> prerequisites, std::vector<std::string> anti);
  virtual ~Course() = default;
  virtual CourseType type() const noexcept = 0;
  virtual bool accepts(const std::string& symbol) const noexcept = 0;
  virtual bool counts_in_gpa(const std::string& symbol, ThesisState state) const noexcept = 0;
  virtual bool earns_credits(const std::string& symbol, ThesisState state) const noexcept = 0;

  const std::string code;
  const int credits;
  const Category category;
  const std::vector<Prerequisite> prerequisites;
  const std::vector<std::string> anti;
};

std::string course_type_name(CourseType type);

}  // namespace acaderp
