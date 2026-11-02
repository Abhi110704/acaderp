# Group 20: MT26017 Akshat Siliyan and MT26009 Abhiyanshu Anand
CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -Werror -O2

.PHONY: all clean

all: acaderp

acaderp: src/grp_20_AcadERP.cpp src/grp_20_AcadERP.h
	$(CXX) $(CXXFLAGS) src/grp_20_AcadERP.cpp -o acaderp

clean:
	rm -f acaderp acaderp.exe
