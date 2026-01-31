CXX ?= c++
CXXFLAGS ?= -std=c++23 -O0 -ggdb3
OBJ = main.o miniaudio.o

build: $(OBJ)
	$(CXX) $(CXXFLAGS) -o limenoise $(OBJ)

clean:
	rm -f *.o limenoise

.PHONY: clean
