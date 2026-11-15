// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "grp_20_AcademicTypes.h"
#include "grp_20_Course.h"
#include "grp_20_ThesisRecord.h"

namespace acaderp {

struct Attempt {
  std::string course;
  std::string term;
  std::string grade;
  ThesisRecord thesis;
  bool improvement = false;
  std::vector<GradeEvent> grade_history;
};

struct GradeChange {
  std::string reason;
  std::string replacement;
  void operator()(Attempt& attempt, const Course& course,
                  const std::string& term) const;
};

void swap(Attempt& lhs, Attempt& rhs) noexcept;

struct Student {
  std::string roll;
  std::string name;
  std::vector<Attempt> attempts;
  const Attempt* counting_attempt(const std::string& code, const Course& course) const;
};

long long decimal_hundredths(const std::string& value);
std::pair<std::string, int> parse_term(const std::string& term);

}  // namespace acaderp
