// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <string>
#include <utility>
#include "grp_20_Exceptions.h"

namespace acaderp {

class Grade {
 public:
  const std::string symbol;
  const int points;
  const bool is_pass;
  const bool is_final;
 private:
  Grade(std::string grade_symbol, int grade_points, bool passed, bool final_grade)
      : symbol(std::move(grade_symbol)), points(grade_points),
        is_pass(passed), is_final(final_grade) {}
  friend Grade make_grade(const std::string& symbol);
};

Grade make_grade(const std::string& symbol);
int grade_rank(const std::string& symbol);

}  // namespace acaderp
