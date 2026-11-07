/**
 * @file shape_detection.hpp
 * This file declares vision functions for identifying objects.
 */
#pragma once

#include <opencv2/opencv.hpp>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace csd {

using namespace cv;
using namespace std;

/**
 * @brief Contains all colors with respective HSV ranges for object ID
 */
struct ColorRange {
  string name;
  vector<pair<Scalar, Scalar>> ranges; // upper and lower bounds for color ranges
};

/**
 * @brief Contains measurement data for each shape detected
 */
struct ShapeMeasurements {
  vector<Point> approx;
  int numCorners = 0;
  double aspect = 0;
  double circularity = 0;
  int fineCorners = 0; //this is to see if the corners are curved or not
  double solidity = 0; //this is going to be area / hull to combat glare and random blobs as detections
};

/**
 * @brief Contains data for each object detected
 */
struct Detection {
  string colorName;
  string shape;
  vector<Point> singleContour;  //the outline to draw
  Rect box;
  Point center;
  ShapeMeasurements measurements;  // for the debug line
  int largestContour = -1;
};

/**
 * @brief Read in color ranges from file
 */
inline vector<ColorRange> loadColors(const string& path){
  vector<ColorRange> colors;
  FileStorage colorFile(path, FileStorage::READ);
  if (!colorFile.isOpened()) {
    cerr << "Could not open color file: " << path << endl;
    return colors;   // empty list
  }

  for (const FileNode& node : colorFile["colors"]) {
    ColorRange c;
    node["name"] >> c.name;

    for (const FileNode& r : node["ranges"]) {
      vector<int> v;
      r >> v;                      // reads one [lowH, lowS, lowV, highH, highS, highV] row
      if (v.size() != 6) continue; // skip malformed rows
      c.ranges.push_back({ Scalar(v[0], v[1], v[2]),
                           Scalar(v[3], v[4], v[5]) });
    }
    colors.push_back(c);
  }
  return colors;
}

/**
 * @brief Scale `img` to `targetWidth`
 */
inline Mat resizeImg(const Mat& img, int targetWidth){
  if (img.empty()){
    cout << "Could not read the image" << endl;
    return img;
  }
  Mat resized_img; //to keep all used images the same size and consistent
  double scale = (double)targetWidth / img.cols;
  resize(img, resized_img, Size(), scale, scale, INTER_AREA);
  return resized_img;
}

/**
 * @brief Mask the HSV image based on color
 */
inline Mat maskBasedOnColor(const Mat& hsv_values, const ColorRange& currentColor){
  Mat colorDetectionRange = Mat::zeros(hsv_values.size(), CV_8UC1);
  for (size_t i = 0; i < currentColor.ranges.size(); i++){
    const pair<Scalar, Scalar>& r = currentColor.ranges[i];
    Mat partial;
    inRange(hsv_values, r.first, r.second, partial); //first is lower bound, second is upper bound
    bitwise_or(colorDetectionRange, partial, colorDetectionRange);
  }
  Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
  morphologyEx(colorDetectionRange, colorDetectionRange, MORPH_OPEN, kernel);
  morphologyEx(colorDetectionRange, colorDetectionRange, MORPH_CLOSE, kernel);
  return colorDetectionRange;
}

/**
 * @brief Calculate shape measurement data for a contour
 */
inline ShapeMeasurements shapeData(const vector<Point>& singleContour){
  //shape measurements
  ShapeMeasurements dataResult;

  vector<Point> hull;
  convexHull(singleContour, hull);

  double perimeter = arcLength(hull, true);
  approxPolyDP(hull, dataResult.approx, 0.02 * perimeter, true);
  dataResult.numCorners = dataResult.approx.size();

  vector<Point> fineApprox;
  approxPolyDP(hull, fineApprox, 0.005 * perimeter, true);
  dataResult.fineCorners = fineApprox.size(); //this is for seeing if there are any curves

  RotatedRect rect = minAreaRect(hull);
  double w = rect.size.width, h = rect.size.height;
  dataResult.aspect = max(w, h) / min(w, h);

  double area = contourArea(hull);
  dataResult.circularity = 4 * CV_PI * area / (perimeter * perimeter);
  dataResult.solidity = contourArea(singleContour) / area;

  return dataResult;
}

/**
 * @brief Determine shape of a contour
 */
inline string classifyShape(const ShapeMeasurements& data){
  if (data.circularity > 0.7 && data.aspect < 1.2 && data.fineCorners >= 8) {
    if (data.aspect < .9)
      return "sphere";
    else
      return "cylinder";
  }
  else if(data.numCorners == 4) //2D figures
    return "rectangle/square";
  else if (data.numCorners >= 6) {
      int curvedVotes = 0;
      /*
      basically, in real testing the limits are much finer, and have a lot more overlap

      so need a way to be able to differentiate between then when the limits are overlapping
      introducing the voting system!
      where depending on how many votes it has, it decides if it's a cylinder, cube, or rect. prism
      */
      if (data.numCorners >= 7) //cylinders usually had more than 7 corners
        curvedVotes++;
      if (data.circularity >= 0.895)
        curvedVotes++;
      if (data.aspect < 1.56)
        curvedVotes++;
      if (curvedVotes >= 2)
        return "cylinder";
      else if (data.aspect < 1.2)
        return "cube";
      else
        return "rect. prism";
  }
  return  "unknown";
}

/**
 * @brief Find all objects in frame
 */
inline vector<Detection> detectObjects(const Mat& hsv_values, const ColorRange& currentColor,
                                       double minContourArea = 400.0, double minSolidity = 0.88){
  vector<Detection> results;

  Mat colorDetectionRange = maskBasedOnColor(hsv_values, currentColor);

  vector<vector<Point>> contours;
  findContours(colorDetectionRange, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

  //we need to loop through the data for the multiple blocks to show at the same time
  for (size_t i = 0; i < contours.size(); i++){
    if (contourArea(contours[i]) < minContourArea) continue; //this will skip the small specks

    Detection shapeDetection;
    shapeDetection.singleContour = contours[i];
    shapeDetection.box = boundingRect(contours[i]);
    Moments m = moments(contours[i]);
    shapeDetection.center = Point(cvRound(m.m10 / m.m00), cvRound(m.m01 / m.m00)); //center of the object in (resized) image pixels
    shapeDetection.measurements = shapeData(contours[i]);
    shapeDetection.shape = classifyShape(shapeDetection.measurements);
    shapeDetection.colorName = currentColor.name;

    //need to combat the glare and objects that aren't actually objects (AKA false detections)
    if (shapeDetection.measurements.solidity < minSolidity) continue; // basically, skip the false detections

    results.push_back(shapeDetection);
  }

  return results;
}

/**
 * @brief Draw detected objects on the raw color image frame
 */
inline void drawDetectedObject(Mat& img, const Detection& data, int numDetections,
                               const string& detail = "") {
  Scalar greenOutline(0,255,0);
  polylines(img, data.singleContour, true, greenOutline, 2);

  //this is for the circles showing detected corners
  for (unsigned int i =0; i<data.measurements.approx.size(); i++){
      circle(img, data.measurements.approx[i], 10, Scalar(255, 0, 0), 1, 8, 0);
  }

  //this marks the center of the detected object
  circle(img, data.center, 4, greenOutline, FILLED);

  //this is for a better label output
  string title = data.colorName + " " + data.shape;
  string detailText = detail;
  if (detailText.empty()) {
    ostringstream stats;
    stats << "Pixel Center Coords (x,y): (" << data.center.x << ", " << data.center.y << ")";
    detailText = stats.str();
  }

  int font = FONT_HERSHEY_SIMPLEX;
  int base = 0;
  Size titleSize  = getTextSize(title,  font, 0.6, 2, &base);
  Size detailSize = getTextSize(detailText, font, 0.4, 1, &base);
  int tagW = max(titleSize.width, detailSize.width) + 12;
  int tagH = titleSize.height + detailSize.height + 18;

  //tag position
  int tagX = 10;
  int tagY = 10 + numDetections * (tagH + 6);
  rectangle(img, Rect(tagX, tagY, tagW, tagH), greenOutline, FILLED);
  putText(img, title,  Point(tagX + 6, tagY + titleSize.height + 5), font, 0.6, Scalar(0, 0, 0), 2);
  putText(img, detailText, Point(tagX + 6, tagY + tagH - 6), font, 0.4, Scalar(0, 0, 0), 1);
}

}  // namespace csd
