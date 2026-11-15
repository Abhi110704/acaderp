// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "grp_20_AcadERP.h"

namespace acaderp {

class ErpException : public std::runtime_error {
 public:
  ErpException(std::string code, const std::string& message)
      : std::runtime_error(message), code_(std::move(code)) {}
  const std::string& code() const noexcept { return code_; }

 private:
  std::string code_;
};

#define ERP_ERROR(name, base, code_value, message_value) \
  class name : public base {                             \
   public:                                                \
    name() : base(code_value, message_value) {}           \
  }

class InputException : public ErpException {
 public:
  InputException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(ParseException, InputException, "E_PARSE", "Invalid command syntax");

class EntityException : public ErpException {
 public:
  EntityException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(DuplicateEntityException, EntityException, "E_DUPLICATE", "Entity already exists");
ERP_ERROR(UnknownStudentException, EntityException, "E_UNKNOWN_STUDENT", "Student not found");
ERP_ERROR(UnknownCourseException, EntityException, "E_UNKNOWN_COURSE", "Course not found");
ERP_ERROR(InvalidCourseException, EntityException, "E_COURSE_DEF", "Invalid course definition");

class GradeException : public ErpException {
 public:
  GradeException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(InvalidGradeSymbolException, GradeException, "E_GRADE_SYMBOL", "Invalid grade symbol");
ERP_ERROR(GradeTypeMismatchException, GradeException, "E_GRADE_TYPE", "Grade does not match course type");
ERP_ERROR(NotRegisteredException, GradeException, "E_NOT_REGISTERED", "No matching registration");
ERP_ERROR(GradeAlreadyFinalException, GradeException, "E_GRADE_FINAL", "Grade is already final");
ERP_ERROR(InvalidThesisTransitionException, GradeException, "E_THESIS_TRANSITION", "Invalid thesis transition");
ERP_ERROR(ThesisTerminatedException, GradeException, "E_THESIS_TERMINATED", "Thesis is terminated");

class RegistrationException : public ErpException {
 public:
  RegistrationException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(AlreadyPassedException, RegistrationException, "E_ALREADY_PASSED", "Course already passed");
ERP_ERROR(DuplicateRegistrationException, RegistrationException, "E_DUP_REG", "Registration is already open");
ERP_ERROR(PrerequisiteNotMetException, RegistrationException, "E_PREREQ", "Prerequisite not met");
ERP_ERROR(AntiRequisiteException, RegistrationException, "E_ANTIREQ", "Anti-requisite already passed");
ERP_ERROR(CreditLimitExceededException, RegistrationException, "E_CREDIT_LIMIT", "Term credit limit exceeded");
ERP_ERROR(ThesisNotAllowedException, RegistrationException, "E_THESIS_NOT_ALLOWED", "Thesis eligibility requirements not met");

class ComputationException : public ErpException {
 public:
  ComputationException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(NoGpaDataException, ComputationException, "E_NO_GPA", "No GPA eligible attempts");

class PersistenceException : public ErpException {
 public:
  PersistenceException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(SaveIoException, PersistenceException, "E_SAVE_IO", "Could not write save file");
ERP_ERROR(LoadIoException, PersistenceException, "E_LOAD_IO", "Could not read save file");
ERP_ERROR(LoadFormatException, PersistenceException, "E_LOAD_FORMAT", "Save file is invalid or incompatible");

class OperatorException : public ErpException {
 public:
  OperatorException(const std::string& code, const std::string& message)
      : ErpException(code, message) {}
};
ERP_ERROR(InvalidOperatorException, OperatorException, "E_OPERATOR", "Grade changes require the DEAN token");
ERP_ERROR(InvalidCorrectionException, OperatorException, "E_CORRECTION", "Grade correction is not valid");
ERP_ERROR(NotFinalGradeException, GradeException, "E_NOT_FINAL", "Only a final grade can be corrected");
#undef ERP_ERROR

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

Grade make_grade(const std::string& symbol) {
  static const std::unordered_map<std::string, int> points = {
      {"A", 10}, {"A-", 9}, {"B", 8}, {"B-", 7}, {"C", 6},
      {"C-", 5}, {"D", 4}, {"E", 2}, {"F", 0}};
  const auto found = points.find(symbol);
  if (found != points.end()) return {symbol, found->second, found->second >= 4, true};
  if (symbol == "I") return {symbol, 0, false, false};
  if (symbol == "S") return {symbol, 0, true, true};
  if (symbol == "X") return {symbol, 0, false, true};
  throw InvalidGradeSymbolException();
}

int grade_rank(const std::string& symbol) {
  static const std::vector<std::string> order = {"F", "E", "D", "C-", "C", "B-", "B", "A-", "A"};
  const auto found = std::find(order.begin(), order.end(), symbol);
  return found == order.end() ? -1 : static_cast<int>(found - order.begin());
}

std::string course_type_name(CourseType type) {
  if (type == CourseType::Regular) return "REGULAR";
  if (type == CourseType::Su) return "SU";
  return "THESIS";
}

struct Prerequisite {
  std::string course;
  std::string minimum;
};

class Course {
 public:
  Course(std::string code, int credits, Category category,
         std::vector<Prerequisite> prerequisites, std::vector<std::string> anti)
      : code(std::move(code)), credits(credits), category(category),
        prerequisites(std::move(prerequisites)), anti(std::move(anti)) {}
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

class RegularCourse final : public Course {
 public:
  using Course::Course;
  CourseType type() const noexcept override { return CourseType::Regular; }
  bool accepts(const std::string& s) const noexcept override {
    return s == "A" || s == "A-" || s == "B" || s == "B-" || s == "C" ||
           s == "C-" || s == "D" || s == "E" || s == "F" || s == "I";
  }
  bool counts_in_gpa(const std::string& s, ThesisState) const noexcept override { return !s.empty() && s != "I"; }
  bool earns_credits(const std::string& s, ThesisState) const noexcept override { return grade_rank(s) >= grade_rank("D"); }
};
class SuCourse final : public Course {
 public:
  using Course::Course;
  CourseType type() const noexcept override { return CourseType::Su; }
  bool accepts(const std::string& s) const noexcept override { return s == "S" || s == "X" || s == "I"; }
  bool counts_in_gpa(const std::string&, ThesisState) const noexcept override { return false; }
  bool earns_credits(const std::string& s, ThesisState) const noexcept override { return s == "S"; }
};
class ThesisCourse final : public Course {
 public:
  using Course::Course;
  CourseType type() const noexcept override { return CourseType::Thesis; }
  bool accepts(const std::string& s) const noexcept override { return s == "S" || s == "X"; }
  bool counts_in_gpa(const std::string&, ThesisState state) const noexcept override { return state == ThesisState::Final; }
  bool earns_credits(const std::string& s, ThesisState state) const noexcept override {
    return state == ThesisState::Final && grade_rank(s) >= grade_rank("D");
  }
};

class CourseMaterial {
 public:
  virtual ~CourseMaterial() = default;
  virtual std::unique_ptr<CourseMaterial> clone() const = 0;
};
class TextCourseMaterial final : public CourseMaterial {
 public:
  explicit TextCourseMaterial(std::string text) : text_(std::move(text)) {}
  std::unique_ptr<CourseMaterial> clone() const override { return std::make_unique<TextCourseMaterial>(*this); }
  const std::string& text() const noexcept { return text_; }
 private:
  std::string text_;
};
class CourseMaterialSet {
 public:
  CourseMaterialSet() = default;
  CourseMaterialSet(const CourseMaterialSet& other) {
    materials_.reserve(other.materials_.size());
    for (const auto& item : other.materials_) materials_.push_back(item->clone());
  }
  CourseMaterialSet& operator=(CourseMaterialSet other) noexcept { swap(*this, other); return *this; }
  void add(std::unique_ptr<CourseMaterial> item) { materials_.push_back(std::move(item)); }
  std::size_t size() const noexcept { return materials_.size(); }
  const CourseMaterial& at(std::size_t index) const { return *materials_.at(index); }
 private:
  std::vector<std::unique_ptr<CourseMaterial>> materials_;
  friend void swap(CourseMaterialSet& lhs, CourseMaterialSet& rhs) noexcept { lhs.materials_.swap(rhs.materials_); }
};

bool term_after(const std::string& lhs, const std::string& rhs);
class ThesisRecord {
 public:
  ThesisState state() const noexcept { return state_; }
  void submit_progress(const std::string& registration_term, const std::string& term, const std::string& symbol) {
    if (state_ == ThesisState::Terminated) throw ThesisTerminatedException();
    if (state_ == ThesisState::Final) throw GradeAlreadyFinalException();
    if (last_progress_term_ == term) throw GradeAlreadyFinalException();
    if (term_after(registration_term, term) ||
        (!last_progress_term_.empty() && !term_after(term, last_progress_term_)))
      throw InvalidThesisTransitionException();
    ThesisRecord updated = *this;
    if (symbol == "S") { updated.state_ = ThesisState::InProgress; updated.previous_x_ = false; }
    else if (updated.state_ == ThesisState::AtRisk && updated.previous_x_) {
      updated.state_ = ThesisState::Terminated; updated.previous_x_ = true;
    } else { updated.state_ = ThesisState::AtRisk; updated.previous_x_ = true; }
    updated.last_progress_term_ = term;
    swap(*this, updated);
  }
  void convert() {
    if (state_ == ThesisState::Terminated) throw ThesisTerminatedException();
    if (state_ == ThesisState::Final) throw GradeAlreadyFinalException();
    if (state_ != ThesisState::InProgress) throw InvalidThesisTransitionException();
    state_ = ThesisState::Final;
  }
 private:
  ThesisState state_ = ThesisState::Registered;
  std::string last_progress_term_;
  bool previous_x_ = false;
  friend void swap(ThesisRecord& lhs, ThesisRecord& rhs) noexcept {
    using std::swap;
    swap(lhs.state_, rhs.state_);
    lhs.last_progress_term_.swap(rhs.last_progress_term_);
    swap(lhs.previous_x_, rhs.previous_x_);
  }
};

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
                  const std::string& term) const {
    const Grade grade = make_grade(replacement);
    const bool accepted = course.type() == CourseType::Thesis
        ? grade_rank(replacement) >= 0 : course.accepts(replacement);
    if (!accepted || replacement == "I")
      throw GradeTypeMismatchException();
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
};
inline void swap(Attempt& lhs, Attempt& rhs) noexcept {
  lhs.course.swap(rhs.course);
  lhs.term.swap(rhs.term);
  lhs.grade.swap(rhs.grade);
  using std::swap;
  swap(lhs.thesis, rhs.thesis);
  swap(lhs.improvement, rhs.improvement);
  lhs.grade_history.swap(rhs.grade_history);
}
struct Student {
  std::string roll;
  std::string name;
  std::vector<Attempt> attempts;
  const Attempt* counting_attempt(const std::string& code, const Course& course) const;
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

struct Command { std::vector<std::string> tokens; };

// Reusable hash-node storage grows with the registry and recycles allocations
// when a LOAD replaces it with a smaller student set.
std::pmr::unsynchronized_pool_resource& student_memory_pool() {
  static std::pmr::unsynchronized_pool_resource pool;
  return pool;
}

class Registrar {
 public:
  ProgramRules rules;
  bool program_seen = false;
  std::unordered_map<std::string, std::unique_ptr<Course>> courses;
  std::pmr::unordered_map<std::string, Student> students{&student_memory_pool()};

  void execute(const std::vector<std::string>& t) {
    if (t.empty()) return;
    if (t[0] == "SAVE") {
      require_size(t, 2);
      save(t[1]);
      return;
    }
    if (t[0] == "LOAD") {
      require_size(t, 2);
      load(t[1]);
      return;
    }
    if (is_journal_command(t[0])) {
      std::vector<std::string> saved_command = t;
      journal_.reserve(journal_.size() + 1);
      execute_command(t);
      journal_.push_back(std::move(saved_command));
      return;
    }
    execute_command(t);
  }

 private:
  static bool is_journal_command(const std::string& command) {
    return command == "PROGRAM" || command == "COURSE" ||
           command == "STUDENT" || command == "REGISTER" ||
           command == "GRADE" || command == "CONVERT" ||
           command == "CHANGE";
  }

  void execute_command(const std::vector<std::string>& t) {
    if (t.empty()) return;
    const std::string& cmd = t[0];
    if (cmd == "PROGRAM") { program(t); return; }
    if (cmd == "COURSE") { course(t); return; }
    if (cmd == "STUDENT") { student(t); return; }
    if (cmd == "REGISTER") { require_size(t, 4); register_course(t[1], t[2], t[3]); return; }
    if (cmd == "GRADE") { require_size(t, 5); grade(t[1], t[2], t[3], t[4]); return; }
    if (cmd == "CONVERT") { require_size(t, 4); convert(t[1], t[2], t[3]); return; }
    if (cmd == "CHANGE") { require_size(t, 7); change(t[1], t[2], t[3], t[4], t[5], t[6]); return; }
    if (cmd == "GPA") {
      require_size(t, 2);
      const GpaValue value = gpa(get_student(t[1]));
      std::cout << "GPA " << t[1] << ' ' << format_gpa(value) << '\n';
      return;
    }
    if (cmd == "AVG") {
      require_size(t, 2);
      const GpaValue value = gpa(get_student(t[1]));
      std::cout << "AVG " << t[1] << ' ' << average(value.hundredths) << '\n';
      return;
    }
    if (cmd == "GRAD") { require_size(t, 2); graduation(t[1]); return; }
    if (cmd == "ELIGIBLE") { require_size(t, 4); const auto result = eligibility(t[1], t[2], t[3]);
      std::cout << "ELIGIBLE " << t[1] << ' ' << t[2] << ' ' << (result.empty() ? "YES" : "NO " + result) << '\n'; return; }
    if (cmd == "TRANSCRIPT") { require_size(t, 2); transcript(t[1]); return; }
    throw ParseException();
  }

  void swap_state(Registrar& other) noexcept {
    using std::swap;
    swap(rules, other.rules);
    swap(program_seen, other.program_seen);
    courses.swap(other.courses);
    students.swap(other.students);
    journal_.swap(other.journal_);
  }

  void save(const std::string& path) const {
    if (path.empty()) throw SaveIoException();
    const std::filesystem::path destination(path);
    const std::filesystem::path temporary(path + ".tmp");
    {
      std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
      if (!output) throw SaveIoException();
      output << "ACADERP_SAVE 1\n";
      for (const auto& command : journal_) {
        output << "COMMAND " << command.size();
        for (const auto& token : command) output << ' ' << std::quoted(token);
        output << '\n';
      }
      output.flush();
      if (!output) {
        output.close();
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw SaveIoException();
      }
    }
    std::error_code error;
    std::filesystem::rename(temporary, destination, error);
    if (error) {
      std::error_code ignored;
      std::filesystem::remove(temporary, ignored);
      throw SaveIoException();
    }
    std::cout << "SAVED " << path << '\n';
  }

  void load(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw LoadIoException();
    std::string header;
    if (!std::getline(input, header)) throw LoadFormatException();
    std::istringstream header_stream(header);
    std::string magic, extra;
    int version = 0;
    if (!(header_stream >> magic >> version) || magic != "ACADERP_SAVE" ||
        version != 1 || (header_stream >> extra))
      throw LoadFormatException();

    Registrar candidate;
    std::string line;
    while (std::getline(input, line)) {
      std::istringstream record(line);
      std::string marker;
      std::size_t count = 0;
      if (!(record >> marker >> count) || marker != "COMMAND" ||
          count == 0 || count > line.size() / 3)
        throw LoadFormatException();
      std::vector<std::string> tokens(count);
      for (auto& token : tokens)
        if (!(record >> std::quoted(token))) throw LoadFormatException();
      if (record >> extra || !is_journal_command(tokens.front()))
        throw LoadFormatException();
      try {
        candidate.execute(tokens);
      } catch (const ErpException&) {
        throw LoadFormatException();
      }
    }
    if (input.bad()) throw LoadIoException();
    swap_state(candidate);
    std::cout << "LOADED " << path << '\n';
  }

  static void require_size(const std::vector<std::string>& t, std::size_t n) {
    if (t.size() != n) throw ParseException();
  }
  static int integer(const std::string& s) {
    try {
      std::size_t used = 0;
      const long long n = std::stoll(s, &used);
      if (used != s.size() || n < -2147483648LL || n > 2147483647LL) throw ParseException();
      return static_cast<int>(n);
    } catch (const ParseException&) { throw; }
      catch (const std::exception&) { throw ParseException(); }
  }
  static std::vector<std::string> split_list(const std::string& value) {
    if (value.empty()) throw ParseException();
    std::vector<std::string> result;
    std::stringstream stream(value);
    std::string item;
    while (std::getline(stream, item, ',')) {
      if (item.empty()) throw ParseException();
      result.push_back(item);
    }
    if (value.back() == ',') throw ParseException();
    return result;
  }

  void program(const std::vector<std::string>& t) {
    if (t.size() < 2 || !courses.empty()) throw ParseException();
    ProgramRules candidate = rules;
    for (std::size_t i = 1; i < t.size(); ++i) {
      const auto eq = t[i].find('=');
      if (eq == std::string::npos || eq == 0 || eq + 1 == t[i].size()) throw ParseException();
      const std::string key = t[i].substr(0, eq), value = t[i].substr(eq + 1);
      if (key == "total") candidate.total = integer(value);
      else if (key == "elective") candidate.elective = integer(value);
      else if (key == "mingpa") { (void)decimal_hundredths(value); candidate.min_gpa = value; }
      else if (key == "thesis_min_grade") { const Grade g = make_grade(value); if (grade_rank(g.symbol) < 0) throw ParseException(); candidate.thesis_min_grade = value; }
      else if (key == "thesis_min_credits") candidate.thesis_min_credits = integer(value);
      else if (key == "thesis_min_gpa") { (void)decimal_hundredths(value); candidate.thesis_min_gpa = value; }
      else if (key == "maxload") candidate.maxload = integer(value);
      else throw ParseException();
    }
    using std::swap;
    swap(rules, candidate);
    program_seen = true;
  }
  void course(const std::vector<std::string>& t) {
    if (t.size() < 5) throw ParseException();
    const std::string code = t[1];
    if (code.empty()) throw InvalidCourseException();
    if (courses.count(code) != 0) throw DuplicateEntityException();
    CourseType type;
    if (t[2] == "REGULAR") type = CourseType::Regular;
    else if (t[2] == "SU") type = CourseType::Su;
    else if (t[2] == "THESIS") type = CourseType::Thesis;
    else throw ParseException();
    const int credits = integer(t[3]);
    if (credits < 0 || credits > 24 || (credits == 0 && type != CourseType::Su)) throw InvalidCourseException();
    Category category;
    if (t[4] == "CORE") category = Category::Core;
    else if (t[4] == "ELECTIVE") category = Category::Elective;
    else if (t[4] == "MANDATORY_SU") category = Category::MandatorySu;
    else if (t[4] == "OPEN") category = Category::Open;
    else throw ParseException();
    if (category == Category::MandatorySu && type != CourseType::Su) throw InvalidCourseException();
    std::vector<Prerequisite> pre;
    std::vector<std::string> anti;
    for (std::size_t i = 5; i < t.size(); ++i) {
      if (t[i].rfind("PRE=", 0) == 0) {
        for (const auto& item : split_list(t[i].substr(4))) {
          const auto colon = item.find(':');
          const std::string p = item.substr(0, colon);
          if (p == code || courses.count(p) == 0) throw InvalidCourseException();
          const std::string minimum = colon == std::string::npos
                                          ? (courses.at(p)->type() == CourseType::Su ? "S" : "D")
                                          : item.substr(colon + 1);
          const Grade g = make_grade(minimum);
          const bool valid_minimum = courses.at(p)->type() == CourseType::Su
              ? minimum == "S" : grade_rank(g.symbol) >= 0;
          if (!valid_minimum) throw InvalidCourseException();
          pre.push_back({p, minimum});
        }
      } else if (t[i].rfind("ANTI=", 0) == 0) {
        anti = split_list(t[i].substr(5));
        for (const auto& anti_code : anti)
          if (anti_code == code || courses.count(anti_code) == 0)
            throw InvalidCourseException();
      } else throw ParseException();
    }
    std::unique_ptr<Course> created;
    if (type == CourseType::Regular) created = std::make_unique<RegularCourse>(code, credits, category, pre, anti);
    else if (type == CourseType::Su) created = std::make_unique<SuCourse>(code, credits, category, pre, anti);
    else created = std::make_unique<ThesisCourse>(code, credits, category, pre, anti);
    courses.emplace(code, std::move(created));
  }
  void student(const std::vector<std::string>& t) {
    require_size(t, 3);
    if (t[1].empty() || t[2].empty()) throw ParseException();
    if (students.count(t[1]) != 0) throw DuplicateEntityException();
    students.emplace(t[1], Student{t[1], t[2], {}});
  }
  Student& get_student(const std::string& roll) {
    auto it = students.find(roll);
    if (it == students.end()) throw UnknownStudentException();
    return it->second;
  }
  const Student& get_student_const(const std::string& roll) const {
    auto it = students.find(roll);
    if (it == students.end()) throw UnknownStudentException();
    return it->second;
  }
  const Course& get_course(const std::string& code) const {
    auto it = courses.find(code);
    if (it == courses.end()) throw UnknownCourseException();
    return *it->second;
  }
  const Attempt* counting(const Student& s, const std::string& code) const {
    const Course& c = get_course(code);
    return s.counting_attempt(code, c);
  }
  bool passed(const Student& s, const std::string& code) const {
    const Attempt* a = counting(s, code);
    if (a == nullptr) return false;
    const Course& c = get_course(code);
    return c.earns_credits(a->grade, a->thesis.state());
  }
  bool open_attempt(const Attempt& a, const Course& c) const {
    if (c.type() == CourseType::Thesis)
      return a.thesis.state() != ThesisState::Final && a.thesis.state() != ThesisState::Terminated;
    return a.grade.empty() || a.grade == "I";
  }
  std::string eligibility(const std::string& roll, const std::string& code, const std::string& term) const {
    const Student& s = get_student_const(roll);  // E1 student precedes course.
    const Course& c = get_course(code);
    (void)parse_term(term);
    const Attempt* latest = counting(s, code);
    bool improving = false;
    if (latest != nullptr && passed(s, code)) {
      improving = c.type() == CourseType::Regular && (latest->grade == "C-" || latest->grade == "D");
      if (!improving) return "E2";
      bool already_improved = std::any_of(s.attempts.begin(), s.attempts.end(), [&](const Attempt& a) {
        return a.course == code && a.improvement;
      });
      if (already_improved) return "E2";
    }
    for (const auto& a : s.attempts)
      if (a.course == code && open_attempt(a, c)) return "E3";
    for (const auto& p : c.prerequisites) {
      const Attempt* a = counting(s, p.course);
      if (a == nullptr || !passed(s, p.course) ||
          (p.minimum == "S" ? a->grade != "S" : grade_rank(a->grade) < grade_rank(p.minimum))) return "E4";
    }
    for (const auto& ant : c.anti) if (passed(s, ant)) return "E5";
    long long load = 0;
    for (const auto& a : s.attempts) {
      const Course& registered = get_course(a.course);
      if (a.term == term && (registered.type() != CourseType::Thesis || a.term == term)) load += registered.credits;
    }
    if (load + c.credits > rules.maxload) return "E6";
    if (c.type() == CourseType::Thesis) {
      if (earned_credits(s) < rules.thesis_min_credits) return "E7";
      try {
        const auto g = gpa(s);
        if (g.hundredths < decimal_hundredths(rules.thesis_min_gpa)) return "E7";
      } catch (const NoGpaDataException&) {
        if (decimal_hundredths(rules.thesis_min_gpa) > 0) return "E7";
      }
      for (const auto& a : s.attempts) {
        if (get_course(a.course).type() == CourseType::Thesis &&
            (open_attempt(a, get_course(a.course)) || passed(s, a.course))) return "E7";
      }
    }
    return "";
  }
  void register_course(const std::string& roll, const std::string& code, const std::string& term) {
    const std::string failure = eligibility(roll, code, term);
    if (failure == "E2") throw AlreadyPassedException();
    if (failure == "E3") throw DuplicateRegistrationException();
    if (failure == "E4") throw PrerequisiteNotMetException();
    if (failure == "E5") throw AntiRequisiteException();
    if (failure == "E6") throw CreditLimitExceededException();
    if (failure == "E7") throw ThesisNotAllowedException();
    Student& s = get_student(roll);
    const Course& c = get_course(code);
    const Attempt* latest = counting(s, code);
    const bool improvement = latest != nullptr && passed(s, code) && c.type() == CourseType::Regular;
    s.attempts.push_back(Attempt{code, term, "", ThesisRecord{}, improvement, {}});
  }
  Attempt& matching_attempt(Student& s, const std::string& code, const std::string& term) {
    for (auto it = s.attempts.rbegin(); it != s.attempts.rend(); ++it)
      if (it->course == code && it->term == term) return *it;
    throw NotRegisteredException();
  }
  void grade(const std::string& roll, const std::string& code, const std::string& term, const std::string& symbol) {
    (void)parse_term(term);
    Student& s = get_student(roll);
    const Course& c = get_course(code);
    const Grade value = make_grade(symbol);
    if (!c.accepts(symbol)) throw GradeTypeMismatchException();
    Attempt* attempt = nullptr;
    if (c.type() == CourseType::Thesis) {
      for (auto it = s.attempts.rbegin(); it != s.attempts.rend(); ++it) {
        if (it->course == code && !term_after(it->term, term)) {
          attempt = &*it;
          break;
        }
      }
      if (attempt == nullptr) throw NotRegisteredException();
    } else attempt = &matching_attempt(s, code, term);
    (void)value;
    Attempt updated = *attempt;
    if (c.type() != CourseType::Thesis) {
      if (!updated.grade.empty() && updated.grade != "I") throw GradeAlreadyFinalException();
      if (updated.grade == "I" && symbol == "I") throw GradeAlreadyFinalException();
      updated.grade = symbol;
    } else updated.thesis.submit_progress(updated.term, term, symbol);
    updated.grade_history.push_back(GradeEvent{term, symbol, false, "", "", ""});
    swap(*attempt, updated);
  }
  void convert(const std::string& roll, const std::string& code, const std::string& symbol) {
    Student& s = get_student(roll);
    const Course& c = get_course(code);
    const Grade value = make_grade(symbol);
    if (c.type() != CourseType::Thesis) throw GradeTypeMismatchException();
    if (grade_rank(symbol) < 0) throw GradeTypeMismatchException();
    auto it = std::find_if(s.attempts.rbegin(), s.attempts.rend(), [&](const Attempt& a) { return a.course == code; });
    if (it == s.attempts.rend()) throw NotRegisteredException();
    (void)value;
    Attempt updated = *it;
    updated.thesis.convert();
    updated.grade = symbol;
    updated.grade_history.push_back(GradeEvent{"", symbol, true, "", "", ""});
    swap(*it, updated);
  }
  void change(const std::string& dean_token, const std::string& roll,
              const std::string& code, const std::string& term,
              const std::string& symbol, const std::string& reason) {
    if (dean_token != "DEAN") throw InvalidOperatorException();
    const bool empty_reason = reason.empty() ||
        std::all_of(reason.begin(), reason.end(), [](unsigned char c) {
          return std::isspace(c) != 0;
        });
    if (empty_reason) throw InvalidCorrectionException();
    (void)parse_term(term);
    Student& student = get_student(roll);
    const Course& course = get_course(code);
    Attempt* target = nullptr;
    for (auto it = student.attempts.rbegin(); it != student.attempts.rend(); ++it) {
      if (it->course == code && it->term == term) {
        target = &*it;
        break;
      }
    }
    if (target == nullptr) throw NotRegisteredException();
    Attempt updated = *target;
    GradeChange{reason, symbol}(updated, course, term);
    swap(*target, updated);
  }
  GpaValue gpa(const Student& s) const {
    GpaValue result;
    for (const auto& entry : courses) {
      const Course& c = *entry.second;
      const Attempt* a = counting(s, c.code);
      if (a == nullptr || !c.counts_in_gpa(a->grade, a->thesis.state())) continue;
      result.numerator += static_cast<long long>(c.credits) * make_grade(a->grade).points;
      result.denominator += c.credits;
    }
    if (result.denominator == 0) throw NoGpaDataException();
    const long long scaled = result.numerator * 100;
    result.hundredths = scaled / result.denominator;
    if ((scaled % result.denominator) * 2 >= result.denominator) ++result.hundredths;
    return result;
  }
  static std::string format_gpa(const GpaValue& g) {
    std::ostringstream out;
    out << (g.hundredths / 100) << '.' << std::setw(2) << std::setfill('0') << (g.hundredths % 100);
    return out.str();
  }
  static std::string average(long long h) {
    if (h >= 950) return "A";
    if (h >= 850) return "A-";
    if (h >= 750) return "B";
    if (h >= 650) return "B-";
    if (h >= 550) return "C";
    if (h >= 450) return "C-";
    if (h >= 350) return "D";
    if (h >= 100) return "E";
    return "F";
  }
  long long earned_credits(const Student& s) const {
    long long total = 0;
    for (const auto& entry : courses) {
      const Course& c = *entry.second;
      const Attempt* a = counting(s, c.code);
      if (a != nullptr && passed(s, c.code)) total += c.credits;
    }
    return total;
  }
  void graduation(const std::string& roll) const {
    const Student& s = get_student_const(roll);
    std::vector<std::string> failures;
    if (earned_credits(s) < rules.total) failures.push_back("R1");
    for (const auto& entry : courses)
      if (entry.second->category == Category::Core && !passed(s, entry.first)) { failures.push_back("R2"); break; }
    long long elective_credits = 0;
    for (const auto& entry : courses)
      if (entry.second->category == Category::Elective && passed(s, entry.first)) elective_credits += entry.second->credits;
    if (elective_credits < rules.elective) failures.push_back("R3");
    for (const auto& entry : courses)
      if (entry.second->category == Category::MandatorySu) {
        const Attempt* a = counting(s, entry.first);
        if (a == nullptr || a->grade != "S") { failures.push_back("R4"); break; }
      }
    bool thesis_ok = false;
    for (const auto& entry : courses) if (entry.second->type() == CourseType::Thesis) {
      const Attempt* a = counting(s, entry.first);
      if (a != nullptr && a->thesis.state() == ThesisState::Final &&
          grade_rank(a->grade) >= grade_rank(rules.thesis_min_grade)) thesis_ok = true;
    }
    if (!thesis_ok) failures.push_back("R5");
    bool gpa_ok = false;
    try { gpa_ok = gpa(s).hundredths >= decimal_hundredths(rules.min_gpa); }
    catch (const NoGpaDataException&) { gpa_ok = false; }
    if (!gpa_ok) failures.push_back("R6");
    bool pending = false;
    for (const auto& a : s.attempts) {
      const Course& c = get_course(a.course);
      if (c.type() != CourseType::Thesis && (a.grade.empty() || a.grade == "I")) pending = true;
    }
    if (pending) failures.push_back("R7");
    std::cout << "GRAD " << roll << (failures.empty() ? " YES" : " NO ");
    for (std::size_t i = 0; i < failures.size(); ++i) {
      if (i != 0) std::cout << ',';
      std::cout << failures[i];
    }
    std::cout << '\n';
  }
  void transcript(const std::string& roll) const {
    const Student& s = get_student_const(roll);
    std::cout << "TRANSCRIPT " << roll;
    for (const auto& a : s.attempts) {
      std::cout << " | " << a.course << '@' << a.term << ':';
      if (a.grade.empty()) std::cout << "PENDING"; else std::cout << a.grade;
      const Course& course = get_course(a.course);
      const bool has_history = !a.grade_history.empty();
      if (course.type() == CourseType::Thesis || has_history) {
        std::cout << " [";
        if (course.type() == CourseType::Thesis) {
          const ThesisState state = a.thesis.state();
          const char* name = state == ThesisState::Registered ? "REGISTERED" :
              state == ThesisState::InProgress ? "IN_PROGRESS" :
              state == ThesisState::AtRisk ? "AT_RISK" :
              state == ThesisState::Terminated ? "TERMINATED" : "FINAL";
          std::cout << "state=" << name;
          if (has_history) std::cout << ';';
        }
        if (has_history) {
          std::cout << "history=";
          for (std::size_t i = 0; i < a.grade_history.size(); ++i) {
            if (i != 0) std::cout << ',';
            const auto& event = a.grade_history[i];
            if (!event.operator_id.empty()) {
              std::cout << "CHANGE:" << event.operator_id << '@' << event.term
                        << ':' << event.replaced_symbol << "->";
            } else if (event.conversion) std::cout << "CONVERT:";
            else std::cout << event.term << ':';
            std::cout << event.symbol;
            if (!event.reason.empty()) std::cout << ":reason=" << std::quoted(event.reason);
          }
        }
        std::cout << ']';
      }
    }
    std::cout << '\n';
  }

  std::vector<std::vector<std::string>> journal_;
};

class CommandParser {
 public:
  Command parse(const std::string& line) const {
    const auto first = std::find_if_not(line.begin(), line.end(), [](unsigned char c) {
      return std::isspace(c) != 0;
    });
    if (first == line.end() || *first == '#') return Command{};

    std::istringstream input(line);
    std::vector<std::string> tokens;
    while (input >> std::ws && input.peek() != std::char_traits<char>::eof()) {
      std::string token;
      if (input.peek() == '"') {
        if (!(input >> std::quoted(token))) throw ParseException();
      } else if (!(input >> token)) {
        throw ParseException();
      }
      const auto next = input.peek();
      if (next != std::char_traits<char>::eof() &&
          std::isspace(static_cast<unsigned char>(next)) == 0)
        throw ParseException();
      tokens.push_back(std::move(token));
    }
    if (tokens.empty()) return Command{};
    if (tokens.front().empty()) throw ParseException();
    if (tokens.front().front() == '#') return Command{};

    const std::string& name = tokens.front();
    std::size_t exact_size = 0;
    if (name == "PROGRAM") {
      if (tokens.size() < 2) throw ParseException();
    } else if (name == "COURSE") {
      if (tokens.size() < 5) throw ParseException();
    } else if (name == "STUDENT") exact_size = 3;
    else if (name == "REGISTER") exact_size = 4;
    else if (name == "GRADE") exact_size = 5;
    else if (name == "CONVERT") exact_size = 4;
    else if (name == "CHANGE") exact_size = 7;
    else if (name == "SAVE" || name == "LOAD") exact_size = 2;
    else if (name == "GPA" || name == "AVG" || name == "GRAD" || name == "TRANSCRIPT")
      exact_size = 2;
    else if (name == "ELIGIBLE") exact_size = 4;
    else throw ParseException();

    if (exact_size != 0 && tokens.size() != exact_size) throw ParseException();
    return Command{std::move(tokens)};
  }
};

}  // namespace acaderp

int acaderp::run_cli() {
  Registrar registrar;
  CommandParser parser;
  std::string line;
  std::size_t line_number = 0;
  try {
  while (std::getline(std::cin, line)) {
    ++line_number;
    try {
      const acaderp::Command command = parser.parse(line);
      if (command.tokens.empty()) continue;
      registrar.execute(command.tokens);
    } catch (const acaderp::ErpException& error) {
      std::cout << "ERROR " << line_number << ' ' << error.code() << '\n';
      std::cerr << error.what() << '\n';
    }
  }
  } catch (...) {
    std::cerr << "FATAL\n";
    return 2;
  }
  return 0;
}

int main() { return acaderp::run_cli(); }
