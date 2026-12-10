CC ?= gcc
CXX ?= g++
LDFLAGS = -lpthread

TARGET = 2048
OBJS = 2048.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

2048.o: 2048.c shared.h
	$(CC) $(CFLAGS) -c 2048.c -o 2048.o

graph.o: graph.cpp shared.h
	$(CXX) $(CXXFLAGS) -c graph.cpp -o graph.o

clean:
	rm $(OBJS) $(TARGET)
