#pragma once
#include "vex.h"

class DistanceReset {
  private:
    float front_sensor_offsetX;
    float front_sensor_offsetY;

    float left_sensor_offsetX;
    float left_sensor_offsetY;

    float right_sensor_offsetX;
    float right_sensor_offsetY;

    float back_sensor_offsetX;
    float back_sensor_offsetY;
  public:
    vex::distance LeftDistance;
    vex::distance RightDistance;
    vex::distance FrontDistance;
    vex::distance BackDistance;

    DistanceReset(int LeftDistancePort, int RightDistancePort, int FrontDistancePort, int BackDistancePort);
    void set_right_sensor_offset(float right_sensor_offsetX, float right_sensor_offsetY);
    void set_left_sensor_offset(float left_sensor_offsetX, float left_sensor_offsetY);
    void set_front_sensor_offset(float front_sensor_offsetX, float front_sensor_offsetY);
    void set_back_sensor_offset(float back_sensor_offsetX, float back_sensor_offsetY);

    void localToGlobal(float local_X_position, float local_Y_position, float orientation_rad, float& X_position, float& Y_position);
    float beamToWall(float sensor_x, float sensor_y, float beam_x, float beam_y, float field_half_size, bool& hits_x_wall, float& other_wall_gap);

    void reset_position(float &robot_X, float &robot_Y, float &robot_angle);
};