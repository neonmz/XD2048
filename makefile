CC = gcc
CXX = g++
CFLAGS = -g
CXXFLAGS = -g
LDFLAGS = -leasyx -lmsvcrt-os

TARGET = 2048.exe
OBJS = 2048.o graph.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

2048.o: 2048.c shared.h
	$(CC) $(CFLAGS) -c 2048.c -o 2048.o

graph.o: graph.cpp shared.h
	$(CXX) $(CXXFLAGS) -c graph.cpp -o graph.o

clean:
	del /Q $(OBJS) $(TARGET) 2>nul || exit 0
