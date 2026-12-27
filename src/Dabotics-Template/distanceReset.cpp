#include "vex.h"


DistanceReset::DistanceReset(int LeftDistancePort, int RightDistancePort, int FrontDistancePort, int BackDistancePort): 
  LeftDistance(distance(LeftDistancePort)), 
  RightDistance(distance(RightDistancePort)), 
  FrontDistance(distance(FrontDistancePort)), 
  BackDistance(distance(BackDistancePort)) 
{}

void DistanceReset::set_right_sensor_offset(float right_sensor_offsetX, float right_sensor_offsetY){
  this->right_sensor_offsetX = right_sensor_offsetX;
  this->right_sensor_offsetY = right_sensor_offsetY;
}

void DistanceReset::set_left_sensor_offset(float left_sensor_offsetX, float left_sensor_offsetY){
  this->left_sensor_offsetX = left_sensor_offsetX;
  this->left_sensor_offsetY = left_sensor_offsetY;
}

void DistanceReset::set_front_sensor_offset(float front_sensor_offsetX, float front_sensor_offsetY){
  this->front_sensor_offsetX = front_sensor_offsetX;
  this->front_sensor_offsetY = front_sensor_offsetY;
}

void DistanceReset::set_back_sensor_offset(float back_sensor_offsetX, float back_sensor_offsetY){
  this->back_sensor_offsetX = back_sensor_offsetX;
  this->back_sensor_offsetY = back_sensor_offsetY;
}

// As a analogy, think of the local x and y postions as two vectors perperdicular to each other.
// To obtain the new horizontal vector which is the x position, 
// we obtain the horizontal component of the local x vector and 
// add it to the horizontal component of the local y vector. 
// The same is done for the vertical vector which is the y position. 
// You then add the horizontal component of both vectors to get the new x position.
// The same is done for the vertical component of both vectors to get the new y position. 
// This is done by multiplying the local x position by the cosine of the orientation to get the horizontal component.
// Multiplying it by the sine of the orientation to get the vertical component. 
// The same is done for the local y position but with sine and cosine swapped.
// Overall Essentially this is just vector addition but with the components robots coordinates and the orientation of the robot is the angle pheta
void DistanceReset::localToGlobal(float local_X_position, float local_Y_position, float orientation_rad, float& X_position, float& Y_position){
  X_position = local_X_position * cos(orientation_rad) + local_Y_position * sin(orientation_rad);
  Y_position = local_X_position * sin(orientation_rad) + local_Y_position * cos(orientation_rad);
}

float DistanceReset::beamToWall(float sensor_x, float sensor_y, float beam_x, float beam_y, float field_half_size, bool& hits_x_wall, float& other_wall_gap){

}