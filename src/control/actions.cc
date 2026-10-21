#include "control/actions.hh"
#include <iostream>
using std::cout, std::endl;

// Return true if action is succesful

bool Actions::scan() {
  /*Possible implementation*/
  /*There will be a region boundary of the working area ie: 0-180 degrees*/
  // Set the arm in a position that allows it to scan the working area
  
  // Loop while working area remains
    // Use vision to look for objects
    // Store objects in a vector
    // OR stop at condition
    // Move the arm base
    cout << "Implement Scan" << endl;
    
  return true;
}

bool Actions::approach() {
  // Move closer to the focus object
  cout << "Implement Approach" << endl;
  return true;
}

bool Actions::inspect() {
  // Use vision elements to inspect the target from a closer point of view
  // Runs depth perception?
  cout << "Implement Inspect" << endl;
  return true;
}

bool Actions::orientForPickup() {
  // Claw is opened if not previously done so
  // Move arm so opened claw surrounds the object
  cout << "Implement Orient" << endl;
  return true;
}

bool Actions::closeClaw() {
  // Close the claw
  // Wait for grasping to finish
  // Determined through servo feedback? (read servo position data?)
  cout << "Implement Close Claw" << endl;
  return true;
}

bool Actions::returnToNeutralWithObject() {
  // Return to neutral position while object is held
  cout << "Implement Neutral w/ Object" << endl;
  return true;
}

bool Actions::moveToDropoff() {
  // Orient arm to delivery / relocation position
  cout << "Implement Dropoff" << endl;
  return true;
}

bool Actions::openClaw() {
  // Release object
  cout << "Implement Release" << endl;
  return true;
}

bool Actions::returnToStandby() {
  // Returns arm to neutral position
  // Enters standby mode awaiting new commands
  // Receives a command
    // Receives command parameters
    cout << "Implement Return" << endl;
  return true;
}

void Actions::onFault(State state) {
  // Possible error handling
  // Different actions may be needed depending on the state that failed
  cout << "Implement errror handling" << endl;
}
