test: test.cc ../ObjPool.hpp
	g++ -o $@ $^ -lgtest

test_speed: test.cc ../ObjPool.hpp
	g++ -O2 -DNDEBUG test.cc -o test -lgtest

.PHONY: clean
clean:
	rm -rf test
