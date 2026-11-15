// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_Student.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <utility>

#include "grp_20_Exceptions.h"
#include "grp_20_Grade.h"

namespace acaderp {

void GradeChange::operator()(Attempt& attempt, const Course& course,
                             const std::string& term) const {
  const Grade grade = make_grade(replacement);
  const bool accepted = course.type() == CourseType::Thesis
      ? grade_rank(replacement) >= 0 : course.accepts(replacement);
  if (!accepted || replacement == "I") throw GradeTypeMismatchException();
  const bool final = course.type() == CourseType::Thesis
      ? attempt.thesis.state() == ThesisState::Final
      : !attempt.grade.empty() && attempt.grade != "I";
  if (!final) throw NotFinalGradeException();
  if (attempt.grade == replacement) throw InvalidCorrectionException();
  const std::string previous = attempt.grade;
  attempt.grade = grade.symbol;
  attempt.grade_history.push_back(
      GradeEvent{term, grade.symbol, false, "DEAN", previous, reason});
}

void swap(Attempt& lhs, Attempt& rhs) noexcept {
  lhs.course.swap(rhs.course);
  lhs.term.swap(rhs.term);
  lhs.grade.swap(rhs.grade);
  using std::swap;
  swap(lhs.thesis, rhs.thesis);
  swap(lhs.improvement, rhs.improvement);
  lhs.grade_history.swap(rhs.grade_history);
}

long long decimal_hundredths(const std::string& value) {
  const auto dot = value.find('.');
  if (dot == std::string::npos || dot == 0 || dot + 3 != value.size() ||
      value.find('.', dot + 1) != std::string::npos)
    throw ParseException();
  const std::string whole = value.substr(0, dot);
  const std::string fraction = value.substr(dot + 1);
  const auto digits = [](const std::string& part) {
    return !part.empty() && std::all_of(part.begin(), part.end(),
        [](unsigned char c) { return std::isdigit(c) != 0; });
  };
  if (!digits(whole) || !digits(fraction)) throw ParseException();
  try {
    std::size_t used = 0;
    const long long integral = std::stoll(whole, &used);
    if (used != whole.size() || integral > (std::numeric_limits<long long>::max() - 99) / 100)
      throw ParseException();
    return integral * 100 + std::stoll(fraction);
  } catch (const ParseException&) {
    throw;
  } catch (const std::exception&) {
    throw ParseException();
  }
}

std::pair<std::string, int> parse_term(const std::string& term) {
  const auto dash = term.find('-');
  if (dash != 4 || term.size() != 6 || term[5] < '1' || term[5] > '3' ||
      !std::all_of(term.begin(), term.begin() + 4, [](unsigned char c) { return std::isdigit(c) != 0; }))
    throw ParseException();
  return {term.substr(0, 4), term[5] - '0'};
}

bool term_after(const std::string& lhs, const std::string& rhs) {
  const auto a = parse_term(lhs);
  const auto b = parse_term(rhs);
  return a.first > b.first || (a.first == b.first && a.second > b.second);
}

const Attempt* Student::counting_attempt(const std::string& code, const Course& course) const {
  const Attempt* latest = nullptr;
  for (auto it = attempts.rbegin(); it != attempts.rend(); ++it) {
    if (it->course != code) continue;
    const bool final = course.type() == CourseType::Thesis
        ? (it->thesis.state() == ThesisState::Final || it->thesis.state() == ThesisState::Terminated)
        : (!it->grade.empty() && it->grade != "I");
    if (final && (latest == nullptr || term_after(it->term, latest->term))) latest = &*it;
  }
  return latest;
}

}  // namespace acaderp
