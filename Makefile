# To Benchmark

SOURCES = src/Main.cpp src/API.cpp
CXXFLAGS = -std=c++17 -Wall -DNDEBUG

gcc_unoptimized:
	@echo "    -- GCC --"
	@g++ $(CXXFLAGS) $(SOURCES) -o maze_un_optimized_gcc

clang_unoptimized:
	@echo "    -- CLANG --"
	@clang++ $(CXXFLAGS) $(SOURCES) -o maze_un_optimized_clang

gcc_optimized:
	@echo "    -- GCC --"
	@g++ -Os $(CXXFLAGS) $(SOURCES) -o maze_optimized_gcc

clang_optimized:
	@echo "    -- CLANG --"
	@clang++ -Oz $(CXXFLAGS) $(SOURCES) -o maze_optimized_clang

all:
	@echo "\n un-Optimized Build..."
	@make gcc_unoptimized
	@make clang_unoptimized
	@echo "\n    Optimized Build..."
	@make gcc_optimized
	@make clang_optimized
	@echo "\n Done!\n"

clean:
	@rm -f maze_un_optimized_gcc maze_un_optimized_clang maze_optimized_gcc maze_optimized_clang 

.PHONY: gcc_unoptimized clang_unoptimized gcc_optimized clang_optimized all gcc clang clean
