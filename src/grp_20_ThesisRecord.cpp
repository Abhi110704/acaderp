// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_ThesisRecord.h"

#include <utility>

#include "grp_20_Exceptions.h"

namespace acaderp {

void ThesisRecord::submit_progress(const std::string& registration_term,
                                   const std::string& term,
                                   const std::string& symbol) {
  if (state_ == ThesisState::Terminated) throw ThesisTerminatedException();
  if (state_ == ThesisState::Final) throw GradeAlreadyFinalException();
  if (last_progress_term_ == term) throw GradeAlreadyFinalException();
  if (term_after(registration_term, term) ||
      (!last_progress_term_.empty() && !term_after(term, last_progress_term_)))
    throw InvalidThesisTransitionException();
  ThesisRecord updated = *this;
  if (symbol == "S") {
    updated.state_ = ThesisState::InProgress;
    updated.previous_x_ = false;
  } else if (updated.state_ == ThesisState::AtRisk && updated.previous_x_) {
    updated.state_ = ThesisState::Terminated;
    updated.previous_x_ = true;
  } else {
    updated.state_ = ThesisState::AtRisk;
    updated.previous_x_ = true;
  }
  updated.last_progress_term_ = term;
  swap(*this, updated);
}

void ThesisRecord::convert() {
  if (state_ == ThesisState::Terminated) throw ThesisTerminatedException();
  if (state_ == ThesisState::Final) throw GradeAlreadyFinalException();
  if (state_ != ThesisState::InProgress) throw InvalidThesisTransitionException();
  state_ = ThesisState::Final;
}

void swap(ThesisRecord& lhs, ThesisRecord& rhs) noexcept {
  using std::swap;
  swap(lhs.state_, rhs.state_);
  lhs.last_progress_term_.swap(rhs.last_progress_term_);
  swap(lhs.previous_x_, rhs.previous_x_);
}

}  // namespace acaderp
