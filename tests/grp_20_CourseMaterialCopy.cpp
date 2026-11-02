// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#define main acaderp_embedded_main
#include "../src/grp_20_AcadERP.cpp"
#undef main

int main() {
  acaderp::CourseMaterialSet original;
  original.add(std::make_unique<acaderp::TextCourseMaterial>("lecture notes"));
  acaderp::CourseMaterialSet copied = original;
  const auto* original_item =
      dynamic_cast<const acaderp::TextCourseMaterial*>(&original.at(0));
  const auto* copied_item =
      dynamic_cast<const acaderp::TextCourseMaterial*>(&copied.at(0));
  if (original_item == nullptr || copied_item == nullptr) return 1;
  if (original_item == copied_item) return 2;
  if (original_item->text() != copied_item->text()) return 3;
  return 0;
}
