// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace acaderp {

class CourseMaterial {
 public:
  virtual ~CourseMaterial() = default;
  virtual std::unique_ptr<CourseMaterial> clone() const = 0;
};

class TextCourseMaterial final : public CourseMaterial {
 public:
  explicit TextCourseMaterial(std::string text);
  std::unique_ptr<CourseMaterial> clone() const override;
  const std::string& text() const noexcept;

 private:
  std::string text_;
};

class CourseMaterialSet {
 public:
  CourseMaterialSet() = default;
  CourseMaterialSet(const CourseMaterialSet& other);
  CourseMaterialSet& operator=(CourseMaterialSet other) noexcept;
  void add(std::unique_ptr<CourseMaterial> item);
  std::size_t size() const noexcept;
  const CourseMaterial& at(std::size_t index) const;

 private:
  std::vector<std::unique_ptr<CourseMaterial>> materials_;
  friend void swap(CourseMaterialSet& lhs, CourseMaterialSet& rhs) noexcept;
};

void swap(CourseMaterialSet& lhs, CourseMaterialSet& rhs) noexcept;

}  // namespace acaderp
