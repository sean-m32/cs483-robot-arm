#pragma once

#include "control/actions.hh"

enum class State {
  Standby,
  Scan,
  Approach,
  Inspect,
  OrientForPickup,
  CloseClaw,
  ReturnToNeutralWithObject,
  MoveToDropoff,
  OpenClaw,
  ReturnToStandby,
  Fault
};

class ArmStateMachine {
public:
  explicit ArmStateMachine(Actions& actions) : actions_(actions) {}

  State state() const { return state_; }

  /*Sequence: Pick up an object and drop it off at a designated location */
  bool runPickup();

private:
  void runCurrentState();
  Actions& actions_;
  State state_ = State::Standby;
};
