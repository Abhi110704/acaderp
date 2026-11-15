// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_CourseMaterial.h"

#include <utility>

namespace acaderp {

TextCourseMaterial::TextCourseMaterial(std::string text) : text_(std::move(text)) {}

std::unique_ptr<CourseMaterial> TextCourseMaterial::clone() const {
  return std::make_unique<TextCourseMaterial>(*this);
}

const std::string& TextCourseMaterial::text() const noexcept { return text_; }

CourseMaterialSet::CourseMaterialSet(const CourseMaterialSet& other) {
  materials_.reserve(other.materials_.size());
  for (const auto& item : other.materials_) materials_.push_back(item->clone());
}

CourseMaterialSet& CourseMaterialSet::operator=(CourseMaterialSet other) noexcept {
  swap(*this, other);
  return *this;
}

void CourseMaterialSet::add(std::unique_ptr<CourseMaterial> item) {
  materials_.push_back(std::move(item));
}

std::size_t CourseMaterialSet::size() const noexcept { return materials_.size(); }

const CourseMaterial& CourseMaterialSet::at(std::size_t index) const {
  return *materials_.at(index);
}

void swap(CourseMaterialSet& lhs, CourseMaterialSet& rhs) noexcept {
  lhs.materials_.swap(rhs.materials_);
}

}  // namespace acaderp
