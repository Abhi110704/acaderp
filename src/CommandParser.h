#pragma once

#include <string>
#include <vector>

namespace acaderp {

struct Command {
  std::vector<std::string> tokens;
};

class CommandParser {
 public:
  Command parse(const std::string& line) const;
};

}  // namespace acaderp
