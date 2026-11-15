// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_Course.h"

#include <utility>

namespace acaderp {

Course::Course(std::string course_code, int course_credits, Category course_category,
               std::vector<Prerequisite> course_prerequisites,
               std::vector<std::string> anti_requisites)
    : code(std::move(course_code)), credits(course_credits), category(course_category),
      prerequisites(std::move(course_prerequisites)), anti(std::move(anti_requisites)) {}

std::string course_type_name(CourseType type) {
  if (type == CourseType::Regular) return "REGULAR";
  if (type == CourseType::Su) return "SU";
  return "THESIS";
}

}  // namespace acaderp
