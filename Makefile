CXX=g++
CXXFLAGS=-Wall -Wextra -std=c++17

simulador: src/simulador.cpp
	$(CXX) $(CXXFLAGS) -o simulador src/simulador.cpp -lpthread

clean:
	rm -f simulador

.PHONY: clean
