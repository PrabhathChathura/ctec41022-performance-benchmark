CXX ?= g++
REVISION ?= $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
BASE_FLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -DSOURCE_REVISION=\"$(REVISION)\"
COMMON_FLAGS := $(BASE_FLAGS) -fopenmp
SOURCES := src/main.cpp src/cpu.cpp src/memory.cpp src/io.cpp src/mixed.cpp

.PHONY: all help o0 o1 o2 o3 profile valgrind-build clean

all: o3

help:
	@echo "Targets: o0 o1 o2 o3 profile valgrind-build clean"

o0: build/o0/benchmark

o1: build/o1/benchmark

o2: build/o2/benchmark

o3: build/o3/benchmark

profile: build/profile/benchmark

valgrind-build: build/valgrind/benchmark

build/o0/benchmark: $(SOURCES) include/benchmark.hpp include/workloads.hpp
	@mkdir -p $(@D)
	$(CXX) $(COMMON_FLAGS) -O0 -DOPTIMIZATION_LABEL=\"O0\" $(SOURCES) -o $@

build/o1/benchmark: $(SOURCES) include/benchmark.hpp include/workloads.hpp
	@mkdir -p $(@D)
	$(CXX) $(COMMON_FLAGS) -O1 -DOPTIMIZATION_LABEL=\"O1\" $(SOURCES) -o $@

build/o2/benchmark: $(SOURCES) include/benchmark.hpp include/workloads.hpp
	@mkdir -p $(@D)
	$(CXX) $(COMMON_FLAGS) -O2 -DOPTIMIZATION_LABEL=\"O2\" $(SOURCES) -o $@

build/o3/benchmark: $(SOURCES) include/benchmark.hpp include/workloads.hpp
	@mkdir -p $(@D)
	$(CXX) $(COMMON_FLAGS) -O3 -DOPTIMIZATION_LABEL=\"O3\" $(SOURCES) -o $@

build/profile/benchmark: $(SOURCES) include/benchmark.hpp include/workloads.hpp
	@mkdir -p $(@D)
	$(CXX) $(BASE_FLAGS) -Wno-unknown-pragmas -O2 -g -pg -DOPTIMIZATION_LABEL=\"PROFILE\" $(SOURCES) -lgomp -o $@

build/valgrind/benchmark: $(SOURCES) include/benchmark.hpp include/workloads.hpp
	@mkdir -p $(@D)
	$(CXX) $(COMMON_FLAGS) -O1 -g -fno-omit-frame-pointer -DOPTIMIZATION_LABEL=\"VALGRIND\" $(SOURCES) -o $@

clean:
	rm -rf build tmp/*
