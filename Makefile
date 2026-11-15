
# Group 20: MT26017 Akshat Siliyan and MT26009 Abhiyanshu Anand

CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic -Werror -O2

SOURCES := $(wildcard src/*.cpp)

.PHONY: all clean

all: acaderp

acaderp: $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

clean:
	rm -f acaderp acaderp.exe
