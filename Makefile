CXX = clang++
CXXFLAGS = -std=c++17 -O2
INCLUDES = -I./dependencies/include -I/opt/homebrew/include
FRAMEWORKS = -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
LDFLAGS = -L/opt/homebrew/lib -lglfw

TARGET = cinema
SOURCES = main.cpp glad.c washroom.cpp
OBJECTS = $(SOURCES:.cpp=.o)
OBJECTS := $(OBJECTS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) $(FRAMEWORKS) $(LDFLAGS) -o $(TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

%.o: %.c
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
