# MT26009 Abhiyanshu Anand; MT26017 Akshat Siliyan
CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -Werror -O2

.PHONY: all clean

all: acaderp

acaderp: src/MT26009_MT26017_AcadERP.cpp src/MT26009_MT26017_AcadERP.hpp
	$(CXX) $(CXXFLAGS) src/MT26009_MT26017_AcadERP.cpp -o acaderp

clean:
	rm -f acaderp acaderp.exe
