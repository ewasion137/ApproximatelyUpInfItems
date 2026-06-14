CXX = g++
CXXFLAGS = -std=c++17 -Wall
LDFLAGS = -static

TARGET = patcher.exe
SRC = main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
	del $(TARGET)