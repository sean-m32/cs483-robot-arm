# One object found by the color/shape detector.
# header.frame_id (in the parent array) is the color camera's optical frame.

string color                # name from ranges.json, e.g. "red"
string shape                # "cylinder", "cube", "rect. prism", "rectangle/square", "sphere", "unknown"

# Center of the object, in pixels of the ORIGINAL color image (not the resized one)
int32 pixel_x
int32 pixel_y

# Axis-aligned bounding box, same pixel space
int32 box_x
int32 box_y
int32 box_width
int32 box_height

# Depth at the center (median of a small patch of valid depth pixels)
bool depth_valid            # false -> depth_m, distance_m and position are NaN
float32 depth_m             # distance along the camera's optical axis (Z), meters
float32 distance_m          # straight-line distance camera -> center, meters (NaN without camera_info)

# 3D position of the center in the camera optical frame, meters
# x = right, y = down, z = forward. NaN when unavailable.
geometry_msgs/Point position

# Shape measurements, handy for tuning classifyShape()
int32 num_corners
int32 fine_corners
float32 aspect
float32 circularity
float32 solidity
