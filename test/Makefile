All: UnitTest BenchmarkTest

UnitTest: UnitTest.cc ../*.cpp
	@g++ -DDEBUG_TEST -Wall -O0 -g -o $@ $^ -lgtest -lpthread
BenchmarkTest: Benchmark.cc ../*.cpp
	@g++ -DDEBUG_TEST -Wall -O0 -g -o $@ $^ -lgtest -lpthread


.PHONY: clean
clean: 
	rm -rf *Test
