#pragma once
#include <string>
#include <vector>
#include "RadarObj.h"
#include "RobotBase.h"

class Arena
{
private:
std::string m_assign;
int m_board_row_max;
int m_board_col_max;
int m_rounds;
int m_round;
double m_sleepinterval;
bool m_active;
int m_flames;
int m_pits;
int m_mounds;

std::vector<RobotBase*> RobotBay;
std::vector<std::vector<std::string>> m_grid;

public:
Arena(int rows, int cols, int rounds, double sleepinterval, int flames, int pits, int mounds);
~Arena();
int getNumRows();
int getNumCols();
void addRobot(RobotBase* robot);
RobotBase* load_robot(const std::string& shared_lib, void* &handle); 
void robotCompiler();
int gameloop();
void printState();
void printRound();
bool checkSurvivors();
bool checkSurvivor(RobotBase* robot);
void getRadarResults(std::vector<RadarObj>& results, int dir, RobotBase* robot);
bool indexValid(int row, int col);
void addSight(std::vector<RadarObj>& result, int row, int col);
void itLineSight(std::vector<RadarObj>& results, int row, int col, int xit, int yit);
void flameBath(RobotBase* robot, int row, int col);
void addSightR(std::vector<RadarObj>& result, int row, int col);
double magx(int x,int y);
double magy(int x,int y);
void trueAmerican(RobotBase* robot, int row, int col);
void itLineSightR(std::vector<RadarObj>& results, double row, double col, double xit, double yit);
void justGoHam(RobotBase* robot, int row, int col);
void groundZero(RobotBase* robot, int row, int col);
void move(RobotBase* robot, int dir, int speed,int id);
};


