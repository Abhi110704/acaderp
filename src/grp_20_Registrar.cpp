// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <memory_resource>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "grp_20_AcademicTypes.h"
#include "grp_20_CommandParser.h"
#include "grp_20_Course.h"
#include "grp_20_RegularCourse.h"
#include "grp_20_SuCourse.h"
#include "grp_20_ThesisCourse.h"
#include "grp_20_Exceptions.h"
#include "grp_20_Grade.h"
#include "grp_20_Student.h"
#include "grp_20_ThesisRecord.h"
#include "grp_20_AcadERP.h"

namespace acaderp {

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

int run_cli() {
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

}  // namespace acaderp
