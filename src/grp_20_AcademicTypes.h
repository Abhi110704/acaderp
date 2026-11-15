// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <string>
#include <vector>

namespace acaderp {

enum class CourseType { Regular, Su, Thesis };
enum class Category { Core, Elective, MandatorySu, Open };
enum class ThesisState { Registered, InProgress, AtRisk, Terminated, Final };

struct GradeEvent {
  std::string term;
  std::string symbol;
  bool conversion = false;
  std::string operator_id;
  std::string replaced_symbol;
  std::string reason;
};

struct Prerequisite {
  std::string course;
  std::string minimum;
};

struct ProgramRules {
  int total = 160;
  int elective = 24;
  std::string min_gpa = "5.00";
  std::string thesis_min_grade = "C";
  int thesis_min_credits = 100;
  std::string thesis_min_gpa = "6.00";
  int maxload = 24;
};

struct GpaValue {
  long long numerator = 0;
  long long denominator = 0;
  long long hundredths = 0;
};

}  // namespace acaderp
