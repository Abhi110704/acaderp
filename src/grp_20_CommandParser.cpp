// group-20 | MT26017 Akshat Siliyan | MT26009 Abhiyanshu Anand
#include "grp_20_CommandParser.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <utility>

#include "grp_20_Exceptions.h"

namespace acaderp {

Command CommandParser::parse(const std::string& line) const {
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

}  // namespace acaderp
