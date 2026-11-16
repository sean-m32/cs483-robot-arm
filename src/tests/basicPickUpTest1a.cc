#include <bits/stdc++.h>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv4/opencv2/opencv.hpp>
#include "arm/robot_arm.hh"
#include "i2c_driver.hh"
using namespace std;
using namespace cv;

// Minimum continuous duration required (in seconds)
const double STABLE_TIME_THRESHOLD_SEC = 3.0;

// Pixel distance threshold to pair detections across consecutive frames
const double MATCH_DISTANCE_THRESHOLD = 35.0;

// --------------------------------------------------------------------------------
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
    bool processed = false; // Track if robot arm already picked this up (prob change this in future)
};

// ---------------------------------------------------------------------------------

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
    Scalar borderColour = isStable ? Scalar(0, 255, 0) : Scalar(0, 165, 255); // Green if stable, Orange if pending
    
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

// ---------------------------------------------------------------------------------

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: ./vision <image or video path>" << endl;
        return -1;
    }
    string path = argv[1];

    bool isCamera = !path.empty() && all_of(path.begin(), path.end(), ::isdigit);
    bool isStream = path.rfind("http://", 0) == 0;
    bool isVideo  = isCamera || isStream || path.find(".mp4") != string::npos;

    // ---------------------------------------------------------
    // Set Up the Arm
    I2CDriver driver;
    RobotArm arm(driver);

    // Start arm at position overlooking workspace (Home state)
    arm.motionPlanning(7, -2, 0); 
    // ---------------------------------------------------------

    VideoCapture cap;
    Mat stillImage;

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

    // Persistent storage for active tracked targets
    vector<TrackedObject> trackedObjects;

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

        // Gather all raw frame detections across all color categories
        vector<Detection> currentFrameDetections;
        for (size_t i = 0; i < colors.size(); i++) {
            vector<Detection> det = detectObjects(hsv_values, colors[i]);
            currentFrameDetections.insert(currentFrameDetections.end(), det.begin(), det.end());
        }

        // Reset match status flags for existing tracked objects
        for (auto& tracked : trackedObjects) {
            tracked.matchedThisFrame = false;
        }

        auto now = chrono::steady_clock::now();
        int numDetections = 0;

        // For each current detection, attempt to match it with existing tracked objects based on color and proximity (we find the "best match")
        for (const Detection& det : currentFrameDetections) {
            int bestMatchIdx = -1;
            double minDistance = MATCH_DISTANCE_THRESHOLD;

            for (size_t i = 0; i < trackedObjects.size(); i++) {
                if (trackedObjects[i].matchedThisFrame) continue;
                if (trackedObjects[i].colorName != det.colorName) continue;

                double dist = norm(trackedObjects[i].center - det.center); // Calculate the distance between center of tracked object and current detection center
                if (dist < minDistance) {
                    minDistance = dist;
                    bestMatchIdx = i;
                }
            }

            if (bestMatchIdx != -1) {
                // Update tracking position
                trackedObjects[bestMatchIdx].center = det.center;
                trackedObjects[bestMatchIdx].shape = det.shape;
                trackedObjects[bestMatchIdx].matchedThisFrame = true;

                double elapsedSec = chrono::duration<double>(now - trackedObjects[bestMatchIdx].firstSeen).count();
                bool isStable = (elapsedSec >= STABLE_TIME_THRESHOLD_SEC);

                drawDetectedObject(displayImage, det, numDetections, elapsedSec, isStable);

                if (isStable) { // Action the stable detections
                    // Take on Pick up position: mp(8, -4, 0)
                    arm.motionPlanning(8, -4, 0);

                    // Open Claw:
                    arm.moveSegment(6, 170);

                    // Prompt user to Close Claw: 
                    bool confirmed = false;

                    // Wait for user input before grabbing (or wait 't' seconds)
                    cout << "Arm positioned at pick up pose. Press 'y' to close claw" << endl; // Modify deg value for proper grab
                    while (!confirmed) {
                      char key = waitKey(0); 
                      if (key == 'y' || key == 'Y') {
                        confirmed = true;
                      } else if (key == 'q' || key == 27) {
                        return 0; 
                      }
                    }
                    
                    arm.moveSegment(6,50); // Tweak close angle to hold objects snug. 
                    // NEED TO UPDATE Motionplanning in future bc claw angle there is hardcoded. Make sure it matches here and there for a closed position while transporting [LINE 42 in MOTIONPLANNING]
                    // (Assuming same size objects for now)
                    
                    // Reposition based on its color. For now, all red to left, else right
                    if (det.colorName == "red") {
                      cout << det.colorName  << " object detected. Relocating left!" << endl;
                      arm.motionPlanning(0, -4, 4);
                      arm.moveSegment(6, 170);
                    }
                    else {
                      cout << det.colorName << " object detected. Relocating right!" << endl;
                      arm.motionPlanning(0, -4, -4);
                      arm.moveSegment(6, 170);
                    }

                    // Mark the target as processed (it gets erased later on [If theres issues here just erase it here for sake of milestone])
                    trackedObjects[bestMatchIdx].processed = true;
                }
            } else {
                // New object detected, start tracking it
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

        // Remove tracked items. We remove any tracked objects that were not matched in the current frame or were processed/actioned by the robot
        trackedObjects.erase(
            remove_if(trackedObjects.begin(), trackedObjects.end(), // for all tracked objects . .
                [](const TrackedObject& obj) { return !obj.matchedThisFrame || obj.processed; }), // Lambda function. this where it checks 
            trackedObjects.end()
        );

        imshow("Detected Contours", displayImage);
    }
    return 0;
}