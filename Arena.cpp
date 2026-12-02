#include "Arena.h"
#include <algorithm>
#include <random> 
#include <iostream>
#include <string>
#include <dlfcn.h>
#include <fstream>
#include <glob.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

Arena::Arena(int rows, int cols, int rounds, double sleepinterval, int flames, int pits, int mounds)
{
m_board_row_max = rows;
m_board_col_max = cols;
m_rounds = rounds;
m_sleepinterval = sleepinterval;
m_active = true;
m_flames = flames;
m_pits = pits;
m_mounds = mounds;
m_grid.resize(rows);
m_round = 0;
for (auto& row : m_grid)
    row.resize(cols);
for(int r = 0; r < rows; r++)
{
	for(int c = 0; c < cols; c++)
	{
	m_grid[r][c] = "  .";
	}
}

std::vector<int> numbers(rows*cols);
for (int i = 0; i < rows*cols; ++i) 
{
        numbers[i] = i;
}

std::random_device rd;
std::mt19937 g(rd());

std::shuffle(numbers.begin(), numbers.end(), g);
int x;
int y;
int ran;
for(int el = 0; el < flames + pits + mounds; el++)
{
ran = numbers[el];
x = ran % cols;
y = (ran - x) / cols;
if(el<flames)
{
m_grid[y][x][2] = 'F';
}
else if(el<flames+pits)
{
m_grid[y][x][2] = 'P';
}
else if(el<flames+pits+mounds)
{
m_grid[y][x][2] = 'M';
}

}

}


int Arena::getNumRows()
{
return m_board_row_max;
}
int Arena::getNumCols()
{
return m_board_col_max;
}

void Arena::addRobot(RobotBase* robot)
{
robot->get_health();
return;
}




RobotBase* load_robot(const std::string& shared_lib, void* &handle) 
{
    std::cout << "Testing robot from " << shared_lib << "...\n";

    // Dynamically load the shared library
    handle = dlopen(shared_lib.c_str(), RTLD_LAZY);
    if (!handle) 
    {
        std::cerr << "Failed to load " << shared_lib << ": " << dlerror() << '\n';
        return nullptr;
    }

    // Locate the create function to create the robot and 'assign' the function to this 'create_robot' function.
    // RobotFactory is a function pointer type 'typedef'ed in RobotBase.h
    RobotFactory create_robot = (RobotFactory)dlsym(handle, "create_robot");
    if (!create_robot) 
    {
        std::cerr << "Failed to find create_robot in " << shared_lib << ": " << dlerror() << '\n';
        dlclose(handle);
        return nullptr;
    }

    // Instantiate the robot - it will need to be deleted later. This actually calls the function that exists
    // in the ROBOT code! Cool huh! It's in the bottom of the Robot where it says extern "C"
    RobotBase* robot = create_robot();
    if (!robot) 
    {
        std::cerr << "Failed to create robot instance from " << shared_lib << '\n';
        dlclose(handle);
        return nullptr;
    }

    return robot;
}




void Arena::robotCompiler()
{
std::string oplier = "g++ -c RobotBase.cpp";
std::system(oplier.c_str());
std::string dirPath = "./robots"; // change to your subdirectory
for (const auto& entry : std::filesystem::directory_iterator(dirPath))
{       
	const std::string filename = entry.path().filename();
	const std::string shared_lib = "lib" + filename.substr(0, filename.find(".cpp")) + ".so";
	std::string compile_cmd = "g++ -shared -fPIC -o " + shared_lib + " " + filename + " RobotBase.o -I. -std=c++20";
	std::cout << "Compiling " << filename << " to " << shared_lib << "...\n";

	if(!filename.is_regular_file()) 
	{
	std::cout << entry.path().filename() << "\n";
	}
	
	//if(filename.rfind("Robot_", 0) == 0 && path.ext

	int compile_result = std::system(compile_cmd.c_str());
	if (compile_result != 0)
	{
	    std::cerr << "Failed to compile " << filename << " with command: " << compile_cmd << std::endl;
	    continue;
	}
	
	std::cout << "Success!" << std::endl;
}

}








int Arena::gameloop()
{
return 0;
}


void Arena::printState()
{
std::cout << "   ";
for(int i = 0; i < m_board_col_max; i++)
{
	std::cout << " " << std::to_string(i); 
	if(i<10)
	{
	std::cout << " ";
	}
}
std::cout << std::endl;
for(int r = 0; r < m_board_row_max; r++)
{
std::cout << " " << std::to_string(r);
if(r<10)
	{
	std::cout << " ";
	}
for(int c = 0; c < m_board_col_max; c++)
{
	std::cout << m_grid[r][c];
}
std::cout << std::endl;
}
}


void Arena::printRound()
{
	std::cout << "============ Starting Round " << m_round << " ============" << std::endl;
}

bool Arena::checkSurvivors()
{
int live = 0;

for(int r = 0; r < m_board_row_max; r++)
{
for(int c = 0; c < m_board_col_max; c++)
{

if(m_grid[r][c][0] == 'R')
{
live++;
}

}
}

if(live < 2)
{
return true;
}
else
{
return false;
}

}


bool checkSurvivor(RobotBase* robot)
{
if(robot->get_health()<=0)
{
return false;
}
return true;
}





