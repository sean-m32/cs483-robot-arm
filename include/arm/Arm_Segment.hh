#pragma once

class ArmSegment {
  private:
    int servo_id;
    double min_angle;
    double max_angle;

  public:
    ArmSegment(int id, double min, double max);
    bool moveTo(double angle);
};  