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
#include <unordered_set>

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
for(int el = 0; el < static_cast<int>(RobotBay.size()) + flames + pits + mounds; el++)
{
ran = numbers[el];
x = ran % cols;
y = (ran - x) / cols;
if(el<static_cast<int>(RobotBay.size()))
{
m_grid[y][x][0] = 'R';
m_grid[y][x][1] = m_assign[el];
RobotBay[el]->set_boundaries(20,20);
RobotBay[el]->move_to(y,x);
}
else if(el<static_cast<int>(RobotBay.size()) + flames)
{
m_grid[y][x][2] = 'F';
}
else if(el<static_cast<int>(RobotBay.size()) + flames+pits)
{
m_grid[y][x][2] = 'P';
}
else if(el<static_cast<int>(RobotBay.size()) + flames+pits+mounds)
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
    robot->m_name = shared_lib;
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
for(int i = 0; i < static_cast<int>(RobotBay.size()); i++)
{
int dir;
std::vector<RadarObj> results;
int shotrow;
int shotcol;
int movedir;
int movespeed;
printRound();

printState();

std::cout << "The robot: " << RobotBay[i]->m_name << " is moving" << std::endl;

if(checkSurvivors())
{
std::cout << "There is a victor";
break;
}

if(!checkSurvivor(RobotBay[i]))
{
std::cout << "This robot is dead" << std::endl;
continue;
}


//std::cout << RobotBay[i]->print_stats() << std::endl;

RobotBay[i]->get_radar_direction(dir);

std::cout << RobotBay[i]->m_name << " looks at " << dir <<std::endl;

//std::cout << dir << std::endl;

getRadarResults(results,dir,RobotBay[i]);

RobotBay[i]->process_radar_results(results);

if(RobotBay[i]->get_shot_location(shotrow,shotcol))
{
std::cout << RobotBay[i]->m_name << " decides to shoot at (" << shotrow << "," << shotcol << ")" << std::endl;


if(static_cast<int>(RobotBay[i]->get_weapon())==0)
{
std::cout << RobotBay[i]->m_name << " prepares its flamethrower" << std::endl;
flameBath(RobotBay[i],shotrow,shotcol);
}

if(static_cast<int>(RobotBay[i]->get_weapon())==1)
{
std::cout << RobotBay[i]->m_name << " prepares its railgun" << std::endl;
trueAmerican(RobotBay[i],shotrow,shotcol);
}

if(static_cast<int>(RobotBay[i]->get_weapon())==2)
{
std::cout << RobotBay[i]->m_name << " prepares its grenade launcher" << std::endl;
groundZero(RobotBay[i],shotrow,shotcol);
}

if(static_cast<int>(RobotBay[i]->get_weapon())==3)
{
std::cout << RobotBay[i]->m_name << " prepares its hammer" << std::endl;
justGoHam(RobotBay[i],shotrow,shotcol);
}

}
else
{
std::cout << RobotBay[i]->m_name << " decides to move" << std::endl;
RobotBay[i]->get_move_direction(movedir,movespeed);
std::cout << RobotBay[i]->m_name << " moves towards " << movedir << " with speed " << movespeed << std::endl;
move(RobotBay[i],movedir,movespeed,i);
}

m_round++;




}
std::cout << "Type break to end the game. Type anything else to continue." << std::endl;
std::string hi;
std::cin >>hi;
if(hi == "break")
{
break;
}
}
return 0;
}

void Arena::move(RobotBase* robot, int dir, int speed,int id)
{
int row;
int col;
robot->get_current_location(row,col);

if(speed > robot->get_move_speed())
{
speed = robot->get_move_speed();
}





if(dir == 1)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row-1,col))
{
break;
}
if(m_grid[row-1][col][0] == 'R' || m_grid[row-1][col][0] == 'X' || m_grid[row-1][col][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row-1,col);
row = row-1;
col = col;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 2)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row-1,col+1))
{
break;
}
if(m_grid[row-1][col+1][0] == 'R' || m_grid[row-1][col+1][0] == 'X' || m_grid[row-1][col+1][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row-1,col+1);
row = row-1;
col = col+1;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 3)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row,col+1))
{
break;
}
if(m_grid[row][col+1][0] == 'R' || m_grid[row][col+1][0] == 'X' || m_grid[row][col+1][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row,col+1);
row = row;
col = col+1;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 4)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row+1,col+1))
{
break;
}
if(m_grid[row+1][col+1][0] == 'R' || m_grid[row+1][col+1][0] == 'X' || m_grid[row+1][col+1][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row+1,col+1);
row = row+1;
col = col+1;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 5)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row+1,col))
{
break;
}
if(m_grid[row+1][col][0] == 'R' || m_grid[row+1][col][0] == 'X' || m_grid[row+1][col][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row+1,col);
row = row+1;
col = col;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 6)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row+1,col-1))
{
break;
}
if(m_grid[row+1][col-1][0] == 'R' || m_grid[row+1][col-1][0] == 'X' || m_grid[row+1][col-1][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row+1,col-1);
row = row+1;
col = col-1;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 7)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row,col-1))
{
break;
}
if(m_grid[row][col-1][0] == 'R' || m_grid[row][col-1][0] == 'X' || m_grid[row][col-1][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row,col-1);
row = row;
col = col-1;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}

if(dir == 8)
{
for(int i = 0; i < speed; i++)
{
if(!indexValid(row-1,col-1))
{
break;
}
if(m_grid[row-1][col-1][0] == 'R' || m_grid[row-1][col-1][0] == 'X' || m_grid[row-1][col-1][2] == 'M')
{
break;
}
m_grid[row][col][0] = ' ';
m_grid[row][col][1] = '.';
robot->move_to(row-1,col-1);
row = row-1;
col = col-1;
m_grid[row][col][0] = 'R';
m_grid[row][col][1] = m_assign[id];
if(m_grid[row][col][2] == 'F')
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
robot->take_damage((r-(0.1*r*robot->get_armor()))/1);
robot->reduce_armor(1);
if(!checkSurvivor(robot))
{
m_grid[row][col][0] = 'X';
m_grid[row][col][2] = ' ';
break;
}
}
if(m_grid[row][col][2]=='P')
{
robot->disable_movement();
break;
}
}
}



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
std::cout << "Found Robot at (" << row << "," << col << ")" << std::endl;
}
else if(m_grid[row][col][0] == 'X')
{
result.push_back(RadarObj('X',row,col));
std::cout << "Found Dead Robot at (" << row << "," << col << ")" << std::endl;
}
else if(m_grid[row][col][2] == 'M')
{
result.push_back(RadarObj('M',row,col));
std::cout << "Found Mound at (" << row << "," << col << ")" << std::endl;
}
else if(m_grid[row][col][2] == 'F')
{
result.push_back(RadarObj('F',row,col));
std::cout << "Found Flamethrower at (" << row << "," << col << ")" << std::endl;
}
else if(m_grid[row][col][2] == 'P')
{
result.push_back(RadarObj('P',row,col));
std::cout << "Found Pit at (" << row << "," << col << ")" << std::endl;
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



void Arena::groundZero(RobotBase* robot, int row, int col)
{
std::vector<RadarObj> results;
addSightR(results, row,col);
addSightR(results, row+1,col);
addSightR(results, row,col+1);
addSightR(results, row-1,col);
addSightR(results, row,col-1);
addSightR(results, row+1,col+1);
addSightR(results, row+1,col-1);
addSightR(results, row-1,col+1);
addSightR(results, row-1,col-1);
int tarx;
int tary;
for(int i = 0; i < static_cast<int>(results.size()); i++)
{
for(int j = 0; j < static_cast<int>(RobotBay.size()); j++)
{
if(robot != RobotBay[j])
{
RobotBay[j]->get_current_location(tary,tarx);
if(tary == results[i].m_row && tarx == results[i].m_col)
{
int min = 10;
int max = 40;
int r = rand() % (max - min + 1) + min;
RobotBay[j]->take_damage((r-(0.1*r*RobotBay[j]->get_armor()))/1);
RobotBay[j]->reduce_armor(1);
std::cout << robot->m_name << " dealt " << static_cast<int>(r-(0.1*r*RobotBay[j]->get_armor())) << " damage to " << RobotBay[j]->m_name << std::endl;
if(!checkSurvivor(RobotBay[j]))
{
m_grid[tary][tarx][0] = 'X';
}
}
}
}
}


}

void Arena::justGoHam(RobotBase* robot, int row, int col)
{
std::vector<RadarObj> results;

int rcol;
int rrow;
robot->get_current_location(rrow,rcol);
if(row<=rrow+1 && row>=rrow-1 && col<=rcol+1 && col>=rcol-1)
{
addSightR(results, row,col);
}
int tarx;
int tary;
for(int i = 0; i < static_cast<int>(results.size()); i++)
{
for(int j = 0; j < static_cast<int>(RobotBay.size()); j++)
{
if(robot != RobotBay[j])
{
RobotBay[j]->get_current_location(tary,tarx);
if(tary == results[i].m_row && tarx == results[i].m_col)
{
int min = 50;
int max = 60;
int r = rand() % (max - min + 1) + min;
RobotBay[j]->take_damage((r-(0.1*r*RobotBay[j]->get_armor()))/1);
RobotBay[j]->reduce_armor(1);
std::cout << robot->m_name << " dealt " << static_cast<int>(r-(0.1*r*RobotBay[j]->get_armor())) << " damage to " << RobotBay[j]->m_name << std::endl;
if(!checkSurvivor(RobotBay[j]))
{
m_grid[tary][tarx][0] = 'X';
}
}
}
}
}
}


void Arena::flameBath(RobotBase* robot, int row, int col)
{
int rrow;
int rcol;
robot->get_current_location(rrow,rcol);
int rerow = row - rrow;
int recol = col - rcol;
if(rerow == 0 && recol ==0)
{
return;
}
std::vector<RadarObj> results;
addSightR(results, std::round(rrow+magy(recol,rerow)), std::round(rcol+magx(recol,rerow)));
addSightR(results, std::round(rrow+2*magy(recol,rerow)), std::round(rcol+2*magx(recol,rerow)));
addSightR(results, std::round(rrow+3*magy(recol,rerow)), std::round(rcol+3*magx(recol,rerow)));
addSightR(results, std::round(rrow+4*magy(recol,rerow)), std::round(rcol+4*magx(recol,rerow)));

addSightR(results, std::round(rrow+magy(recol,rerow)+0.5*magx(recol,rerow)), std::round(rcol+magx(recol,rerow)-0.5*magy(rerow,recol)));
addSightR(results, std::round(rrow+2*magy(recol,rerow)+0.5*magx(recol,rerow)), std::round(rcol+2*magx(recol,rerow)-0.5*magy(rerow,recol)));
addSightR(results, std::round(rrow+3*magy(recol,rerow)+0.5*magx(recol,rerow)), std::round(rcol+3*magx(recol,rerow)-0.5*magy(rerow,recol)));
addSightR(results, std::round(rrow+4*magy(recol,rerow)+0.5*magx(recol,rerow)), std::round(rcol+4*magx(recol,rerow)-0.5*magy(rerow,recol)));

addSightR(results, std::round(rrow+magy(recol,rerow)+magx(recol,rerow)), std::round(rcol+magx(recol,rerow)-magy(rerow,recol)));
addSightR(results, std::round(rrow+2*magy(recol,rerow)+magx(recol,rerow)), std::round(rcol+2*magx(recol,rerow)-magy(rerow,recol)));
addSightR(results, std::round(rrow+3*magy(recol,rerow)+magx(recol,rerow)), std::round(rcol+3*magx(recol,rerow)-magy(rerow,recol)));
addSightR(results, std::round(rrow+4*magy(recol,rerow)+magx(recol,rerow)), std::round(rcol+4*magx(recol,rerow)-magy(rerow,recol)));

addSightR(results, std::round(rrow+magy(recol,rerow)-0.5*magx(recol,rerow)), std::round(rcol+magx(recol,rerow)+0.5*magy(rerow,recol)));
addSightR(results, std::round(rrow+2*magy(recol,rerow)-0.5*magx(recol,rerow)), std::round(rcol+2*magx(recol,rerow)+0.5*magy(rerow,recol)));
addSightR(results, std::round(rrow+3*magy(recol,rerow)-0.5*magx(recol,rerow)), std::round(rcol+3*magx(recol,rerow)+0.5*magy(rerow,recol)));
addSightR(results, std::round(rrow+4*magy(recol,rerow)-0.5*magx(recol,rerow)), std::round(rcol+4*magx(recol,rerow)+0.5*magy(rerow,recol)));

addSightR(results, std::round(rrow+magy(recol,rerow)-magx(recol,rerow)), std::round(rcol+magx(recol,rerow)+magy(rerow,recol)));
addSightR(results, std::round(rrow+2*magy(recol,rerow)-magx(recol,rerow)), std::round(rcol+2*magx(recol,rerow)+magy(rerow,recol)));
addSightR(results, std::round(rrow+3*magy(recol,rerow)-magx(recol,rerow)), std::round(rcol+3*magx(recol,rerow)+magy(rerow,recol)));
addSightR(results, std::round(rrow+4*magy(recol,rerow)-magx(recol,rerow)), std::round(rcol+4*magx(recol,rerow)+magy(rerow,recol)));
int tarx;
int tary;
for(int i = 0; i < static_cast<int>(results.size()); i++)
{
for(int j = 0; j < static_cast<int>(RobotBay.size()); j++)
{
if(robot != RobotBay[j])
{
RobotBay[j]->get_current_location(tary,tarx);
if(tary == results[i].m_row && tarx == results[i].m_col)
{
int min = 30;
int max = 50;
int r = rand() % (max - min + 1) + min;
RobotBay[j]->take_damage((r-(0.1*r*RobotBay[j]->get_armor()))/1);
RobotBay[j]->reduce_armor(1);

std::cout << robot->m_name << " dealt " << static_cast<int>(r-(0.1*r*RobotBay[j]->get_armor())) << " damage to " << RobotBay[j]->m_name << std::endl;
if(!checkSurvivor(RobotBay[j]))
{
m_grid[tary][tarx][0] = 'X';
}
}
}
}
}
}

void Arena::trueAmerican(RobotBase* robot, int row, int col)
{
int rrow;
int rcol;
robot->get_current_location(rrow,rcol);
int rerow = row - rrow;
int recol = col - rcol;
if(rerow == 0 && recol ==0)
{
return;
}
std::vector<RadarObj> results;
if(magx(recol,rerow) == 0 && magy(recol,rerow) == 0)
{
return;
}
itLineSightR(results,rrow,rcol,magx(recol,rerow),magy(recol,rerow));
int tarx;
int tary;
for(int i = 0; i < static_cast<int>(results.size()); i++)
{
for(int j = 0; j < static_cast<int>(RobotBay.size()); j++)
{
if(robot != RobotBay[j])
{
RobotBay[j]->get_current_location(tary,tarx);
if(tary == results[i].m_row && tarx == results[i].m_col)
{
int min = 10;
int max = 20;
int r = rand() % (max - min + 1) + min;
RobotBay[j]->take_damage((r-(0.1*r*RobotBay[j]->get_armor()))/1);
RobotBay[j]->reduce_armor(1);
std::cout << robot->m_name << " dealt " << static_cast<int>(r-(0.1*r*RobotBay[j]->get_armor())) << " damage to " << RobotBay[j]->m_name << std::endl;
if(!checkSurvivor(RobotBay[j]))
{
m_grid[tary][tarx][0] = 'X';
}


}
}
}
}
}


void Arena::itLineSightR(std::vector<RadarObj>& results, double row, double col, double xit, double yit)
{
if(!(xit == 0 && yit==0))
{
if(indexValid(std::round(row),std::round(col)))
{
addSightR(results,std::round(row),std::round(col));
itLineSightR(results,row+yit,col+xit, xit, yit);
}
}
}


double Arena::magx(int x,int y)
{
return (x)/(std::sqrt(x*x+y*y));
}

double Arena::magy(int x,int y)
{
return (y)/(std::sqrt(x*x+y*y));

}

void Arena::addSightR(std::vector<RadarObj>& result, int row, int col)
{
//std::cout << "checking for robot at (" << row << "," << col << ")" << std::endl; 
if(indexValid(row,col))
{
if(m_grid[row][col][0] == 'R')
{
for(int i = 0; i<static_cast<int>(result.size());i++)
{
if(result[i].m_row == row && result[i].m_col == col)
{
return;
}
}
result.push_back(RadarObj('R',row,col));
std::cout << "succeeded checking for robot at (" << row << "," << col << ")" << std::endl; 
}
}
}
