#pragma once

enum class State;

class Actions {
public:
  bool scan();
  bool approach();
  bool inspect();
  bool orientForPickup();
  bool closeClaw();
  bool returnToNeutralWithObject();
  bool moveToDropoff();
  bool openClaw();
  bool returnToStandby();
  void onFault(State failed_state);

};
