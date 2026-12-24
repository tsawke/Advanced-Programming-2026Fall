CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra
TARGET = candybar
OBJ = main.o candybar.o

$(TARGET): $(OBJ)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.cpp candybar.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f $(OBJ) $(TARGET)
