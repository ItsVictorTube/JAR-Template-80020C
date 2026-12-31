#include "vex.h"

/*
* DistanceReset Class
* This class uses four distance sensors to reset the robot's X and Y position on the field.
* It is heavily based on the RW Template's distance reset code, if anything it is essentially of a copy of their code with a wrapper function and class around it.
*/
DistanceReset::DistanceReset(Drive& chassis, bool metal_field, int LeftDistancePort, int RightDistancePort, int FrontDistancePort, int BackDistancePort) : 
  chassis(chassis),
  field_half_size(metal_field ? 70.25f : 70.2f),
  left(distance(LeftDistancePort)), 
  right(distance(RightDistancePort)), 
  front(distance(FrontDistancePort)), 
  back(distance(BackDistancePort)) 
{}

void DistanceReset::set_right_offset(float x, float y){
  this->right_offset_x = x;
  this->right_offset_y = y;
}

void DistanceReset::set_left_offset(float x, float y){
  this->left_offset_x = x;
  this->left_offset_y = y;
}

void DistanceReset::set_front_offset(float x, float y){
  this->front_offset_x = x;
  this->front_offset_y = y;
}

void DistanceReset::set_back_offset(float x, float y){
  this->back_offset_x = x;
  this->back_offset_y = y;
}

// Tries all four sensors, lets distance_reset_position validate each one,
// and returns the best valid reset (smallest correction wins).
// Returns: 0 = no valid reset, 1 = X reset, 2 = Y reset
int DistanceReset::auto_reset() {
  float robot_x = chassis.get_X_position();
  float robot_y = chassis.get_Y_position();
  float heading_deg = chassis.get_absolute_heading();

  float best_correction = 1e9;
  int best_axis = 0;
  float best_new_position = 0;

  vex::distance* sensors[4] = {&front, &right, &back, &left};
  
  float offsets[4][2] = {
      {front_offset_x, front_offset_y},
      {right_offset_x, right_offset_y},
      {back_offset_x,  back_offset_y},
      {left_offset_x,  left_offset_y}
  };
  float mount_angles[4] = {0, 90, 180, 270};

  constexpr float MAX_ANGLE_DEG = 20.0f;
  constexpr float CORNER_MARGIN = 15.0f;
  constexpr float MAX_CORRECTION = 6.0f;
  constexpr float MAX_SENSOR_RANGE = 78.0f;

  for (int i = 0; i < 4; i++) {
    float reading_in = sensors[i]->objectDistance(vex::distanceUnits::in);
    if (reading_in <= 0 || reading_in > MAX_SENSOR_RANGE) continue;

    float computed_position = 0;
    int result = distanceResetPosition(
        robot_x, robot_y, heading_deg,
        offsets[i][0], offsets[i][1], mount_angles[i],
        reading_in, field_half_size,
        MAX_ANGLE_DEG, CORNER_MARGIN,
        computed_position
    );

    if (result == 0) continue;

    float current_position = (result == 1) ? robot_x : robot_y;
    float correction = fabsf(computed_position - current_position);
    if (correction > MAX_CORRECTION) continue;

    if (correction < best_correction) {
      best_correction = correction;
      best_axis = result;
      best_new_position = computed_position;
    }
  }
  // if the best axis is 1, set the chassis X position to the best new position
  // if the best axis is 2, set the chassis Y position to the best new position
  if (best_axis == 1)
    chassis.set_coordinates(best_new_position, robot_y, heading_deg);
  else if (best_axis == 2)
    chassis.set_coordinates(robot_x, best_new_position, heading_deg);

  return best_axis;
}    

/*
 * distanceResetPosition
 * Works out the robot's X or Y from one distance sensor reading against the field wall.
 * Returns 1 if it found a new X, 2 if it found a new Y, or 0 if the reading should be skipped
 * (beam points into a corner, hits too close to a corner, or hits the wall too steeply).
 * - robot_x, robot_y, heading_deg: Current pose estimate (in inches and degrees).
 * - s_x, s_y: Position of the sensor's face on the robot (in inches, +x = right, +y = forward).
 * - sensor_angle_offset: Direction the sensor faces on the robot (in degrees, 0 = front, 90 = right).
 * - reading_in: Distance the sensor measured (in inches).
 * - field_half_size: Distance from the field center to each wall (in inches).
 * - max_angle_deg: Steepest beam angle allowed, measured from hitting the wall straight on (in degrees).
 * - corner_margin: Skip readings that hit the wall this close to a corner (in inches, 0 = off).
 * - new_pos: Set to the new X or Y.
 */
int DistanceReset::distanceResetPosition(float robot_x, float robot_y, float heading_deg, float s_x, float s_y, float sensor_angle_offset,
                          float reading_in, float field_half_size, float max_angle_deg, float corner_margin, float& new_pos) {
  float beam_rad = to_rad(heading_deg + sensor_angle_offset);
  float beam_x = sin(beam_rad), beam_y = cos(beam_rad);

  // Where the sensor is on the field (kept inside the walls so the beam math stays valid)
  float offset_x = 0, offset_y = 0;
  localToGlobal(s_x, s_y, to_rad(heading_deg), offset_x, offset_y);
  float sensor_x = fmax(-field_half_size + 0.1, fmin(field_half_size - 0.1, robot_x + offset_x));
  float sensor_y = fmax(-field_half_size + 0.1, fmin(field_half_size - 0.1, robot_y + offset_y));

  bool hits_x_wall = false;
  float other_wall_gap = 0;
  float beam_length = beamToWall(sensor_x, sensor_y, beam_x, beam_y, field_half_size, hits_x_wall, other_wall_gap);

  // Too close to call which wall the beam hits
  if (other_wall_gap < 2) {
    return 0;
  }
  // Also too close to call if being a little off (normal odometry drift, up to 2" in X and Y)
  // would change which wall the beam hits. Near a corner at a shallow angle, that's possible.
  const float drift = 2;
  for (int corner = 0; corner < 4; corner++) {
    float check_x = fmax(-field_half_size + 0.1, fmin(field_half_size - 0.1, sensor_x + (corner & 1 ? drift : -drift)));
    float check_y = fmax(-field_half_size + 0.1, fmin(field_half_size - 0.1, sensor_y + (corner & 2 ? drift : -drift)));
    bool hits_x_there = false;
    float gap_there = 0;
    beamToWall(check_x, check_y, beam_x, beam_y, field_half_size, hits_x_there, gap_there);
    if (hits_x_there != hits_x_wall) {
      return 0;
    }
  }
  // Steep angles give unreliable readings
  float facing_wall = hits_x_wall ? fabs(beam_x) : fabs(beam_y);
  if (facing_wall < cos(to_rad(max_angle_deg))) {
    return 0;
  }
  // Corners can hold field elements (e.g. loaders) in front of the wall
  float hit_along_wall = hits_x_wall ? sensor_y + beam_length * beam_y : sensor_x + beam_length * beam_x;
  if (corner_margin > 0 && fabs(hit_along_wall) > field_half_size - corner_margin) {
    return 0;
  }

  // Wall position, minus how far the beam traveled, minus where the sensor sits on the robot
  if (hits_x_wall) {
    new_pos = (beam_x > 0 ? field_half_size : -field_half_size) - reading_in * beam_x - offset_x;
    return 1;
  }
  new_pos = (beam_y > 0 ? field_half_size : -field_half_size) - reading_in * beam_y - offset_y;
  return 2;
}

/*
 * localToGlobal
 * Rotates a robot-relative movement (x = right, y = forward) into field coordinates.
 * Heading is compass style: 0 faces +Y and it increases clockwise.
 */
void DistanceReset::localToGlobal(float local_x, float local_y, float orientation_rad, float& x, float& y) {
  x = local_x * cos(orientation_rad) + local_y * sin(orientation_rad);
  y = -local_x * sin(orientation_rad) + local_y * cos(orientation_rad);
}   

/*
 * beamToWall
 * Distance along a sensor beam to the field wall it hits.
 * - sensor_x, sensor_y: Sensor position on the field (in inches).
 * - beam_x, beam_y: Unit vector the beam points along.
 * - field_half_size: Distance from the field center to each wall (in inches).
 * - hits_x_wall: Set to true if the beam hits an east/west wall (x = +/-half), false for north/south.
 * - other_wall_gap: Set to how much farther the other wall is (small = the beam points into a corner).
 */
float DistanceReset::beamToWall(float sensor_x, float sensor_y, float beam_x, float beam_y, float field_half_size, bool& hits_x_wall, float& other_wall_gap){
  float wall_x = beam_x > 0 ? field_half_size : -field_half_size;
  float wall_y = beam_y > 0 ? field_half_size : -field_half_size;
  float to_wall_x = fabs(beam_x) > 1e-9 ? (wall_x - sensor_x) / beam_x : 1e9;
  float to_wall_y = fabs(beam_y) > 1e-9 ? (wall_y - sensor_y) / beam_y : 1e9;
  hits_x_wall = to_wall_x < to_wall_y;
  other_wall_gap = fabs(to_wall_x - to_wall_y);
  return hits_x_wall ? to_wall_x : to_wall_y;
}