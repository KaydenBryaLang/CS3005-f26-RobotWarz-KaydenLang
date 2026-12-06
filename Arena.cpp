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
m_assign = "!@#$%^&*()_+{}|-=[]|;':<>?,.`~/";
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
robotCompiler();
for (auto& row : m_grid)
    row.resize(cols);
for(int r = 0; r < rows; r++)
{
	for(int c = 0; c < cols; c++)
	{
	m_grid[r][c] = " . ";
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
for(int el = 0; el < RobotBay.size() + flames + pits + mounds; el++)
{
ran = numbers[el];
x = ran % cols;
y = (ran - x) / cols;
if(el<RobotBay.size())
{
m_grid[y][x][0] = 'R';
m_grid[y][x][1] = m_assign[el];
RobotBay[el]->set_boundaries(20,20);
RobotBay[el]->move_to(y,x);
}
else if(el<RobotBay.size() + flames)
{
m_grid[y][x][2] = 'F';
}
else if(el<RobotBay.size() + flames+pits)
{
m_grid[y][x][2] = 'P';
}
else if(el<RobotBay.size() + flames+pits+mounds)
{
m_grid[y][x][2] = 'M';
}

}

}

Arena::~Arena()
{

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
RobotBay.push_back(robot);
return;
}




RobotBase* Arena::load_robot(const std::string& shared_lib, void* &handle) 
{
    std::cout << "Testing robot from " << shared_lib << "...\n";

    // Dynamically load the shared library
    handle = dlopen(("/home/kayde/JustGoHam/CS3005-f26-RobotWarz-KaydenLang/" +shared_lib).c_str(), RTLD_LAZY);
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
std::string oplier = "g++ -std=c++20 -fPIC -I. -c RobotBase.cpp -o RobotBase.o";
std::system(oplier.c_str());
std::string dirPath = "./robots";
for (const auto& entry : std::filesystem::directory_iterator(dirPath))
{      
	const std::string filename = entry.path().filename();
	const std::string shared_lib = "lib" + filename.substr(0, filename.find(".cpp")) + ".so";
	std::string compile_cmd = "g++ -shared -fPIC -o " + shared_lib + " " + "./robots/" + filename + " RobotBase.o -I. -std=c++20";
	std::cout << "Compiling " << filename << " to " << shared_lib << "...\n";

	if(!entry.is_regular_file()) 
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

   	void *handle;
	RobotBase *robot;
  	robot = load_robot(shared_lib, handle);
	addRobot(robot);

	std::cout << "Success!" << std::endl;
}

}








int Arena::gameloop()
{
//Kayden look here cirbvierbvioweubvoiewbvioeubviouewbviuwervbiuewrvbiuervbweiurvbweiovub
while(true)
{
for(int i = 0; i < RobotBay.size(); i++)
{
int dir;
std::vector<RadarObj> results;
int shotrow;
int shotcol;
printRound();

printState();

if(checkSurvivors())
{
break;
}

if(!checkSurvivor(RobotBay[i]))
{
continue;
}


//std::cout << RobotBay[i]->print_stats() << std::endl;

RobotBay[i]->get_radar_direction(dir);

//std::cout << dir << std::endl;

getRadarResults(results,dir,RobotBay[i]);

RobotBay[i]->process_radar_results(results);
if(RobotBay[i]->get_shot_location(shotrow,shotcol))
{



}
else
{



}






}
break;
}
return 0;
}


void Arena::printState()
{
std::cout << "   ";
for(int i = 0; i < m_board_col_max; i++)
{
	std::cout << "  " << std::to_string(i); 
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
	std::cout << " " + m_grid[r][c];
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


bool Arena::checkSurvivor(RobotBase* robot)
{
if(robot->get_health()<=0)
{
return false;
}
return true;
}



void Arena::getRadarResults(std::vector<RadarObj>& results, int dir, RobotBase* robot)
{
int row;
int col;
robot->get_current_location(row,col);
if(dir == 0)
{
addSight(results, row+1,col+1);
addSight(results, row,col+1);
addSight(results, row+1,col);
addSight(results, row-1,col-1);
addSight(results, row,col-1);
addSight(results, row-1,col);
addSight(results, row-1,col+1);
addSight(results, row+1,col-1);
}
if(dir == 1)
{
itLineSight(results,row-1,col,0,-1);
itLineSight(results,row-1,col+1,0,-1);
itLineSight(results,row-1,col-1,0,-1);
}
if(dir == 2)
{
itLineSight(results,row-1,col,1,-1);
itLineSight(results,row-1,col+1,1,-1);
itLineSight(results,row,col+1,1,-1);
}
if(dir == 3)
{
itLineSight(results,row+1,col+1,1,0);
itLineSight(results,row,col+1,1,0);
itLineSight(results,row-1,col+1,1,0);
}
if(dir == 4)
{
itLineSight(results,row+1,col,1,1);
itLineSight(results,row+1,col+1,1,1);
itLineSight(results,row,col+1,1,1);
}
if(dir == 5)
{
itLineSight(results,row+1,col,0,1);
itLineSight(results,row+1,col+1,0,1);
itLineSight(results,row+1,col-1,0,1);
}
if(dir == 6)
{
itLineSight(results,row,col-1,-1,1);
itLineSight(results,row+1,col-1,-1,1);
itLineSight(results,row+1,col,-1,1);
}
if(dir == 7)
{
itLineSight(results,row+1,col-1,-1,0);
itLineSight(results,row-1,col-1,-1,0);
itLineSight(results,row,col-1,-1,0);
}
if(dir == 8)
{
itLineSight(results,row+1,col-1,-1,-1);
itLineSight(results,row+1,col,-1,-1);
itLineSight(results,row,col-1,-1,-1);
}

}



bool Arena::indexValid(int row, int col)
{
if(row < 0){return false;}
if(col < 0){return false;}
if(row >= m_board_row_max){return false;}
if(col >= m_board_col_max){return false;}
return true;
}

void Arena::addSight(std::vector<RadarObj>& result, int row, int col)
{

if(indexValid(row,col))
{

if(m_grid[row][col][0] == 'R')
{
result.push_back(RadarObj('R',row,col));
}
else if(m_grid[row][col][0] == 'X')
{
result.push_back(RadarObj('X',row,col));
}
else if(m_grid[row][col][2] == 'M')
{
result.push_back(RadarObj('M',row,col));
}
else if(m_grid[row][col][2] == 'F')
{
result.push_back(RadarObj('F',row,col));
}
else if(m_grid[row][col][2] == 'P')
{
result.push_back(RadarObj('P',row,col));
}

}
}



void Arena::itLineSight(std::vector<RadarObj>& results, int row, int col, int xit, int yit)
{
if(indexValid(row,col))
{
addSight(results,row,col);
itLineSight(results,row+yit,col+xit, xit, yit);
}
}




