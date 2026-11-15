// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <stdexcept>
#include <string>
#include <utility>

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

}  // namespace acaderp
