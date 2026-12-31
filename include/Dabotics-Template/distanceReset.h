#pragma once
#include "vex.h"

class DistanceReset {
private:
    Drive& chassis;
    float field_half_size;

    float front_offset_x;
    float front_offset_y;
    float right_offset_x;
    float right_offset_y;
    float back_offset_x;
    float back_offset_y;
    float left_offset_x;
    float left_offset_y;

    float MAX_ANGLE_DEG = 20.0f;
    float CORNER_MARGIN = 15.0f;
    float MAX_CORRECTION = 6.0f;
    float MAX_SENSOR_RANGE = 78.0f;   

public:
    vex::distance front;
    vex::distance right;
    vex::distance back;
    vex::distance left;

    DistanceReset(Drive& chassis, bool metal_field = false, int LeftDistancePort, int RightDistancePort, int FrontDistancePort, int BackDistancePort);

    void set_left_offset(float x, float y);
    void set_right_offset(float x, float y);
    void set_front_offset(float x, float y);
    void set_back_offset(float x, float y);

    struct SensorConfig {
        vex::distance& sensor;
        float offset_x;
        float offset_y;
        float mount_angle;
    }; 

    int auto_reset();
    int distanceResetPosition(float robot_x, float robot_y, float heading_deg, float s_x, float s_y, float sensor_angle_offset,
                               float reading_in, float field_half_size, float max_angle_deg, float corner_margin, float& new_pos);
    void localToGlobal(float local_x, float local_y, float orientation_rad, float& x, float& y);
    float beamToWall(float sensor_x, float sensor_y, float beam_x, float beam_y, float field_half_size, bool& hits_x_wall, float& other_wall_gap);   
};   