# Function-Based Vision Detection

`colorShapeDet.cpp` Detects colored regions based on the selected input (camera, video, or image) and estimates shapes using OpenCV.

## Build and Run

Compiling from `src/vision/detection`

```sh
g++ object-identification.cpp -o vision $(pkg-config --cflags --libs opencv4)
```

Running the executable
```
./vision <test filename>
```
Requires a C++17 compiler, OpenCV 4 development libraries, and `pkg-config`. Current testing methods requires a display monitor

MP4 files are used to test video input. Videos loop once they reach the end.

Secondary argument allows the user to define a specific file to load colors from. Example:

```sh
./vision <test filename> <colors json file>
```

## What it does

`main()` executes the following steps for each frame:

1. Resize the image to 640 pixels wide and convert it to HSV, which separates color from brightness.
2. `maskBasedOnColor()` isolates one configured color and cleans up small specks and gaps.
3. `detectObjects()` finds outlines and ignores regions smaller than 300 pixels in area.
4. `shapeData()` measures corners, proportions, and roundness. `classifyShape()` uses these measurements to guess a shape.
5. `drawDetectedObject()` displays outlines, corner markers, centers, and labels.

Process is repeated separately for every color loaded into the program. Focused shape labels include: cube, cylinder, sphere, rectangular prism, cylinder/rectangle, and unknown.


## Color Settings

`colors.json` defines the values of each color through HSV ranges.

```text
[lowH, lowS, lowV, highH, highS, highV]
```
*Red is a special case in HSV. It uses two ranges because it crosses the ends of the hue scale. Ranges need to be adjusted to suit the objects and lighting.

## Controls

- **Q or Escape:** Exit.
- **Space:** Pause until another key is pressed.
- **Left click:** Print the focus pixel's HSV values in the terminal to help tune color ranges.

## Limitations

- The implementation consists of static rule based detection. 
- Detection of 3D shapes based from 2D outlines limits the capability to accurately classify certain objects. 
- Brightness and viewing angle greatly factor into accuracy. 
- <TBD: Multicolored object support>