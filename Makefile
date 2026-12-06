# Compiler
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pedantic

# Targets
all: test_robot Arena



RobotBase.o: RobotBase.cpp RobotBase.h
	g++ -std=c++20 -Wall -Wextra -pedantic -fPIC -I. -c RobotBase.cpp -o RobotBase.o
	#$(CXX) $(CXXFLAGS) -c RobotBase.cpp

Arena.o: Arena.cpp Arena.h
	$(CXX) $(CXXFLAGS) -c Arena.cpp

Arena: Arena.o RobotBase.o
	$(CXX) $(CXXFLAGS) testArena.cpp Arena.o RobotBase.o -ldl -o Arena

test_robot: test_robot.cpp RobotBase.o
	$(CXX) $(CXXFLAGS) test_robot.cpp RobotBase.o -ldl -o test_robot

clean:
	rm -f *.o test_robot *.so Arena
