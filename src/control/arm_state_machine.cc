#include "control/arm_state_machine.hh"

bool ArmStateMachine::runPickup() {
  if (state_ != State::Standby) return false;
  state_ = State::Scan;
  while (state_ != State::Standby && state_ != State::Fault) {
    runCurrentState();
  }
  return state_ == State::Standby;
}

void ArmStateMachine::runCurrentState() {
  bool success = false;
  State next = state_;

  switch (state_) {
    case State::Standby:
    case State::Fault:
      return;
    case State::Scan:
      success = actions_.scan();
      next = State::Approach;
      break;
    case State::Approach:
      success = actions_.approach();
      next = State::Inspect;
      break;
    case State::Inspect:
      success = actions_.inspect();
      next = State::OrientForPickup;
      break;
    case State::OrientForPickup:
      success = actions_.orientForPickup();
      next = State::CloseClaw;
      break;
    case State::CloseClaw:
      success = actions_.closeClaw();
      next = State::ReturnToNeutralWithObject;
      break;
    case State::ReturnToNeutralWithObject:
      success = actions_.returnToNeutralWithObject();
      next = State::MoveToDropoff;
      break;
    case State::MoveToDropoff:
      success = actions_.moveToDropoff();
      next = State::OpenClaw;
      break;
    case State::OpenClaw:
      success = actions_.openClaw();
      next = State::ReturnToStandby;
      break;
    case State::ReturnToStandby:
      success = actions_.returnToStandby();
      next = State::Standby;
      break;
  }

  if (success) {
    state_ = next;
  } else {
    const State failed_state = state_;
    state_ = State::Fault;
    actions_.onFault(failed_state);
  }
}
