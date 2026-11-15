// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <string>

#include "grp_20_AcademicTypes.h"

namespace acaderp {

bool term_after(const std::string& lhs, const std::string& rhs);

class ThesisRecord {
 public:
  ThesisState state() const noexcept { return state_; }
  void submit_progress(const std::string& registration_term,
                       const std::string& term, const std::string& symbol);
  void convert();

 private:
  ThesisState state_ = ThesisState::Registered;
  std::string last_progress_term_;
  bool previous_x_ = false;
  friend void swap(ThesisRecord& lhs, ThesisRecord& rhs) noexcept;
};

void swap(ThesisRecord& lhs, ThesisRecord& rhs) noexcept;

}  // namespace acaderp
