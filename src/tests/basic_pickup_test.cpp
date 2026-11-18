#include <bits/stdc++.h>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>
#include "arm/robot_arm.hh"
#include "i2c_driver.hh"

using namespace std;
using namespace cv;

// Minimum continuous duration required (in seconds)
const double STABLE_TIME_THRESHOLD_SEC = 3.0;

// Pixel distance threshold to pair detections across consecutive frames
const double MATCH_DISTANCE_THRESHOLD = 35.0;

// ---------------------------------------------------------------------------------
struct ColorRange {
  string name; 
  vector<pair<Scalar, Scalar>> ranges;
};

struct ShapeMeasurements {
  vector<Point> approx;
  int numCorners;
  double aspect;
  double circularity;
  int fineCorners;
  double solidity;
};

struct Detection {
  string colorName;
  string shape;
  vector<Point> singleContour;
  Rect box;
  Point center;
  ShapeMeasurements measurements;
  int largestContour;
};

// Track persistence of a detected object
struct TrackedObject {
  string colorName;
  string shape;
  Point center;
  chrono::steady_clock::time_point firstSeen;
  bool matchedThisFrame;
  bool processed = false; 
};

// Robot states
enum RobotState {
  SCANNING,
  CENTERING,
  PICKING_UP,
  PLACING,
  RETURNING
};

// --------------------------------------------------------------------------------------------------------
vector<ColorRange> loadColors(const string& path) {
  vector<ColorRange> colors;
  FileStorage colorFile(path, FileStorage::READ);
  if (!colorFile.isOpened()) {
    cerr << "Could not open file " << endl;
    return colors;
  }

  for (const FileNode& node : colorFile["colors"]) {
    ColorRange c;
    node["name"] >> c.name;

    for (const FileNode& r : node["ranges"]) {
      vector<int> v;
      r >> v;
      if (v.size() != 6) continue;
      c.ranges.push_back({ Scalar(v[0], v[1], v[2]),
                           Scalar(v[3], v[4], v[5]) });
    }
    colors.push_back(c);
  }
  return colors;
}

Mat resizeImg(const Mat& img, int targetWidth) {
  if (img.empty()) {
    cout << "Could not read the image" << endl;
    return img;
  }
  Mat resized_img;
  double scale = (double)targetWidth / img.cols;
  resize(img, resized_img, Size(), scale, scale, INTER_AREA);
  return resized_img;
}

Mat loadImg(const string& image_path) {
  Mat img = imread(image_path, IMREAD_COLOR);
  if (img.empty()) {
    cout << "Could not read the image" << endl;
    return img;
  }
  return img; 
}

Mat maskBasedOnColor(const Mat& hsv_values, const ColorRange& currentColor) {
  Mat colorDetectionRange = Mat::zeros(hsv_values.size(), CV_8UC1);
  for (size_t i = 0; i < currentColor.ranges.size(); i++) {
    const pair<Scalar, Scalar>& r = currentColor.ranges[i];
    Mat partial;
    inRange(hsv_values, r.first, r.second, partial);
    bitwise_or(colorDetectionRange, partial, colorDetectionRange);
  }
  Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
  morphologyEx(colorDetectionRange, colorDetectionRange, MORPH_OPEN, kernel);
  morphologyEx(colorDetectionRange, colorDetectionRange, MORPH_CLOSE, kernel);
  return colorDetectionRange;
}

ShapeMeasurements shapeData(const vector<Point>& singleContour) {
  ShapeMeasurements dataResult;

  vector<Point> hull;
  convexHull(singleContour, hull);
  
  double perimeter = arcLength(hull, true);
  approxPolyDP(hull, dataResult.approx, 0.02 * perimeter, true);
  dataResult.numCorners = dataResult.approx.size();

  vector<Point> fineApprox;
  approxPolyDP(hull, fineApprox, 0.005 * perimeter, true);
  dataResult.fineCorners = fineApprox.size();

  RotatedRect rect = minAreaRect(hull);
  double w = rect.size.width, h = rect.size.height;
  dataResult.aspect = max(w, h) / min(w, h); 

  double area = contourArea(hull);
  dataResult.circularity = 4 * CV_PI * area / (perimeter * perimeter);
  dataResult.solidity = contourArea(singleContour) / area;
  
  return dataResult;
}

string classifyShape(const ShapeMeasurements& data) {
  if (data.circularity > 0.7 && data.aspect < 1.2 && data.fineCorners >= 8) {
    if (data.aspect < .9) {
      return "sphere";
    } else {
      return "cylinder";
    }
  } else if (data.numCorners == 4) {
    return "rectangle/square";
  } else if (data.numCorners >= 6) {
    int curvedVotes = 0;
    if (data.numCorners >= 7) curvedVotes++;
    if (data.circularity >= 0.895) curvedVotes++;
    if (data.aspect < 1.56) curvedVotes++;

    if (curvedVotes >= 2) {
      return "cylinder";
    } else if (data.aspect < 1.2) {
      return "cube";
    } else {
      return "rect. prism";
    }
  } else {
    return "unknown";
  }
}

vector<Detection> detectObjects(Mat& hsv_values, const ColorRange& currentColor) {
  vector<Detection> results;
  Mat colorDetectionRange = maskBasedOnColor(hsv_values, currentColor);

  vector<vector<Point>> contours;
  findContours(colorDetectionRange, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

  for (size_t i = 0; i < contours.size(); i++) {
    if (contourArea(contours[i]) < 400) {
      continue;
    }

    Detection shapeDetection;
    shapeDetection.singleContour = contours[i];
    shapeDetection.box = boundingRect(contours[i]);
    Moments m = moments(contours[i]);
    shapeDetection.center = Point(m.m10 / m.m00, m.m01 / m.m00);
    shapeDetection.measurements = shapeData(contours[i]);
    shapeDetection.shape = classifyShape(shapeDetection.measurements);
    shapeDetection.colorName = currentColor.name;

    if (shapeDetection.measurements.solidity < 0.88) {
      continue;
    }

    results.push_back(shapeDetection);
  }
  return results;     
}

void drawDetectedObject(Mat& img, const Detection& data, int numDetections, double elapsedSec, bool isStable) {
  Scalar borderColour = isStable ? Scalar(0, 255, 0) : Scalar(0, 165, 255); 
  
  polylines(img, data.singleContour, true, borderColour, 2);    

  for (unsigned int i = 0; i < data.measurements.approx.size(); i++) {
    circle(img, data.measurements.approx[i], 10, Scalar(255, 0, 0), 1, 8, 0);
  }

  circle(img, data.center, 4, borderColour, FILLED);

  string title = data.colorName + " " + data.shape + (isStable ? " [STABLE]" : " [TIMER]");
  ostringstream stats;
  stats << fixed << setprecision(1) << "Visible: " << elapsedSec << "s / " << STABLE_TIME_THRESHOLD_SEC << "s";
  
  string detail = stats.str();
  int font = FONT_HERSHEY_SIMPLEX;
  int base = 0;
  Size titleSize  = getTextSize(title,  font, 0.6, 2, &base);
  Size detailSize = getTextSize(detail, font, 0.4, 1, &base);
  int tagW = max(titleSize.width, detailSize.width) + 12;
  int tagH = titleSize.height + detailSize.height + 18;

  int tagX = 10;
  int tagY = 10 + numDetections * (tagH + 6);
  rectangle(img, Rect(tagX, tagY, tagW, tagH), borderColour, FILLED);
  putText(img, title,  Point(tagX + 6, tagY + titleSize.height + 5), font, 0.6, Scalar(0, 0, 0), 2);
  putText(img, detail, Point(tagX + 6, tagY + tagH - 6), font, 0.4, Scalar(0, 0, 0), 1);
}

// --------------------------------------------------------------------------------------------------------
int main(int argc, char* argv[]) {
  if (argc < 2) {
    cout << "Usage: ./vision <image or video path>" << endl;
    return -1;
  }
  string path = argv[1];

  string targetColor;
  cout << "Enter the target color to match for left sorting (e.g., red): ";
  cin >> targetColor;

  bool isCamera = !path.empty() && all_of(path.begin(), path.end(), ::isdigit);
  bool isStream = path.rfind("http://", 0) == 0;
  bool isVideo  = isCamera || isStream || path.find(".mp4") != string::npos;

  VideoCapture cap;
  Mat stillImage;

  // ---------------------------------------------------------
  // Set Up the Arm
  I2CDriver driver;
  RobotArm arm(driver);

  // Start arm at position overlooking workspace (Home state)
  arm.motionPlanning(6.55, -2, 0); 

  // ---------------------------------------------------------
  if (isVideo) {
    if (isCamera) {
      cap.open(stoi(path), CAP_V4L2);
    } else {
      cap.open(path);
    }
    if (!cap.isOpened()) {
      cout << "Could not open video/camera: " << path << endl;
      return -1;
    }
  } else {
    stillImage = loadImg(path);
    if (stillImage.empty()) {
      return -1;
    }
  }

  vector<ColorRange> colors = loadColors("colors.json");
  if (colors.empty()) {
    cout << "No colors loaded" << endl;
    return -1;
  } 

  Mat currentHSV;
  namedWindow("Detected Contours");
  setMouseCallback("Detected Contours", [](int event, int x, int y, int, void* data) {
    if (event == EVENT_LBUTTONDOWN) {
      Mat* hsv = static_cast<Mat*>(data);
      if (!hsv->empty())
        cout << "HSV at (" << x << "," << y << "): " << hsv->at<Vec3b>(y, x) << endl;
    }
  }, &currentHSV);

  vector<TrackedObject> trackedObjects;
  RobotState currentState = SCANNING;
  Detection activeTarget;

  double Kp = 0.05;
  const double ALIGN_THRESHOLD = 5.0; // pixels

  while (true) {
    Mat frame;
    if (isVideo) {
      cap >> frame;
      if (frame.empty()) {
        if (isStream || isCamera) {
          cout << "Stream lost" << endl;
          break;
        }
        cap.set(CAP_PROP_POS_FRAMES, 0);
        continue;
      }
    } else {
      frame = stillImage;
    }

    Mat resized_img = resizeImg(frame, 940);
    Point frame_center(resized_img.cols / 2, resized_img.rows / 2);

    Mat hsv_values;
    cvtColor(resized_img, hsv_values, COLOR_BGR2HSV);
    hsv_values.copyTo(currentHSV);

    Mat displayImage = resized_img.clone();

    int k = waitKey(30);
    if (k == 's') {
      imwrite("test-colors/red-center.png", resized_img);
    }
    if (k == 'q' || k == 27) {
      break;
    }
    if (k == ' ') {
      waitKey(0);
    }
    // -------------------------------------------------------------------------
    // STATE MACHINE
    switch (currentState) {
      case SCANNING: {
        putText(displayImage, "SCANNING (Waiting for stable objects)", Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);

        // For all colors, track all current detections in the current frame
        vector<Detection> currentFrameDetections;
        for (size_t i = 0; i < colors.size(); i++) {
            vector<Detection> det = detectObjects(hsv_values, colors[i]);
            for (size_t d = 0; d < det.size(); d++) {
                currentFrameDetections.push_back(det[d]);
            }
        }

        for (size_t i = 0; i < trackedObjects.size(); i++) {
            trackedObjects[i].matchedThisFrame = false;
        }

        auto now = chrono::steady_clock::now();
        int numDetections = 0;

        // For each current detection, attempt to match it with existing tracked objects based on color and proximity (we find the "best match")
        for (size_t i = 0; i < currentFrameDetections.size(); i++) {
            const Detection& det = currentFrameDetections[i];
            int bestMatchIdx = -1;
            double minDistance = MATCH_DISTANCE_THRESHOLD;

            for (size_t j = 0; j < trackedObjects.size(); j++) {
                if (trackedObjects[j].matchedThisFrame) continue;
                if (trackedObjects[j].colorName != det.colorName) continue;

                double dist = norm(trackedObjects[j].center - det.center); 
                if (dist < minDistance) {
                    minDistance = dist;
                    bestMatchIdx = (int)j;
                }
            }

            // For each matched detection, update its values in our tracker (for next frame comparison)
            if (bestMatchIdx != -1) {
                trackedObjects[bestMatchIdx].center = det.center;
                trackedObjects[bestMatchIdx].shape = det.shape;
                trackedObjects[bestMatchIdx].matchedThisFrame = true;

                double elapsedSec = chrono::duration<double>(now - trackedObjects[bestMatchIdx].firstSeen).count();
                bool isStable = (elapsedSec >= STABLE_TIME_THRESHOLD_SEC);

                // Draw all detections. Stable detections that pass duration threshold are GREEN
                drawDetectedObject(displayImage, det, numDetections, elapsedSec, isStable);
            } else { // Track the new unmatched detection(s)
                TrackedObject newObj;
                newObj.colorName = det.colorName;
                newObj.shape = det.shape;
                newObj.center = det.center;
                newObj.firstSeen = now;
                newObj.matchedThisFrame = true;

                trackedObjects.push_back(newObj);
                drawDetectedObject(displayImage, det, numDetections, 0.0, false);
            }
            numDetections++;
        }

        // Find the leftmost stable object (our index @ 'bestStableIdx') and track it as our 'activeTarget'
        int bestStableIdx = -1;
        double minXCoord = 1e9;

        for (size_t i = 0; i < trackedObjects.size(); i++) {
            double elapsedSec = chrono::duration<double>(now - trackedObjects[i].firstSeen).count();
            if (elapsedSec >= STABLE_TIME_THRESHOLD_SEC) {
                if (trackedObjects[i].center.x < minXCoord) {
                    minXCoord = trackedObjects[i].center.x;
                    bestStableIdx = (int)i;
                }
            }
        }

        if (bestStableIdx != -1) {
            activeTarget.colorName = trackedObjects[bestStableIdx].colorName;
            activeTarget.shape = trackedObjects[bestStableIdx].shape;
            activeTarget.center = trackedObjects[bestStableIdx].center;

            cout << "Leftmost stable object: " << activeTarget.colorName << " " << activeTarget.shape 
                  << " at X = " << activeTarget.center.x << ". Switching to CENTERING." << endl;
            
            currentState = CENTERING;
            break;
        }

        // Remove tracked items. We remove any tracked objects that were not matched in the current frame. (filters some noise)
        trackedObjects.erase(
            remove_if(trackedObjects.begin(), trackedObjects.end(),
                [](const TrackedObject& obj) { return !obj.matchedThisFrame || obj.processed; }),
            trackedObjects.end()
        );
        break;
      }

      case CENTERING: { // Center our camera on the 'activeTarget'
        putText(displayImage, "CENTERING", Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2);

        const ColorRange* targetRange = nullptr;
        for (size_t i = 0; i < colors.size(); i++) {
            if (colors[i].name == activeTarget.colorName) {
                targetRange = &colors[i];
                break;
            }
        }

        if (targetRange) {
            vector<Detection> freshDets = detectObjects(hsv_values, *targetRange);

            // prob not efficient method to rescan everything again, dont know if this works. We essentially scan again but find our activeTarget amongst them
            if (!freshDets.empty()) {
                // Find the fresh detection closest to our activeTarget's previous position
                int closestIdx = 0;
                double minDist = 1e9;
                for (size_t i = 0; i < freshDets.size(); i++) {
                    double d = norm(freshDets[i].center - activeTarget.center);
                    if (d < minDist) {
                        minDist = d;
                        closestIdx = (int)i;
                    }
                }

                activeTarget = freshDets[closestIdx];
                drawDetectedObject(displayImage, activeTarget, 0, STABLE_TIME_THRESHOLD_SEC, true);

                double error_x = frame_center.x - activeTarget.center.x;
                double error_y = frame_center.y - activeTarget.center.y;

                if (abs(error_x) < ALIGN_THRESHOLD && abs(error_y) < ALIGN_THRESHOLD) {
                    cout << "Object centered. Switching to PICKING_UP." << endl;
                    trackedObjects.clear(); 
                    currentState = PICKING_UP;
                    break;
                }

                double ctrl_x = Kp * error_x;
                double ctrl_y = Kp * error_y;

                Position currentPos = driver.get_current_position();
                arm.moveSegment(1, currentPos.angle_1 + ctrl_x);
                arm.moveSegment(4, currentPos.angle_4 + ctrl_y);
            } else {
                cout << "[WARNING] Lost target during centering. Reverting to SCANNING." << endl;
                currentState = SCANNING;
            }
        }
        break;
      }

      case PICKING_UP: {
        // >>> [ We could detect distance here from anything in front of the center of frame, then move arm to that location ] <<<

        putText(displayImage, "State: PICKING UP", Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 0), 2);
        imshow("Detected Contours", displayImage);

        // Fetch current waist angle from driver position (maintain our current waist angle to work in current 2d plane)
        Position currentPos = driver.get_current_position();
        double currentWaist = currentPos.angle_1;

        // Move to pickup. Currently, arm will tak a reaching position in the direction of the activeTarget
        arm.moveTo(currentWaist, 97.0, 171.0, 180.0, 90.0, 180.0);

        cout << "Arm positioned at pick up pose. Press 'y' to close claw (moveSegment(6, 50))." << endl; // Modify deg value for proper grab
        bool confirmed = false;

        // Wait for user input before grabbing
        while (!confirmed) {
          imshow("Detected Contours", displayImage);
          char key = waitKey(0); 
          if (key == 'y' || key == 'Y') {
            confirmed = true;
          } else if (key == 'q' || key == 27) {
            return 0; 
          }
        }

        arm.moveSegment(6, 50.0);
        currentState = PLACING;
        break;
      }

      case PLACING: {
        putText(displayImage, "PLACING", Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 0), 2);
        
        bool isTargetMatch = (activeTarget.colorName == targetColor);
        
        if (isTargetMatch) {
          cout << "[MATCH] Placing object to the LEFT: motionPlanning(0, -4, 4)." << endl;
          arm.motionPlanning(0.0, -4.0, 4.0);
        } else {
          cout << "[NON-MATCH] Placing object to the RIGHT: motionPlanning(0, -4, -4)." << endl;
          arm.motionPlanning(0.0, -4.0, -4.0);
        }
        
        arm.moveSegment(6, 180.0);
        currentState = RETURNING;
        break;
      }

      case RETURNING: {
        putText(displayImage, "RETURNING", Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 0, 0), 2);
        
        cout << "Returning arm to home position." << endl;
        arm.motionPlanning(6.55, -2, 0); 

        currentState = SCANNING;
        break;
      }
    }

    imshow("Detected Contours", displayImage);
  }
  return 0;
}
