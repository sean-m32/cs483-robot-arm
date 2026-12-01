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
  /**
   * @brief Color name
   */
  string name;

  /**
   * @brief Minimum/maximum values for the color
   */
  vector<pair<Scalar, Scalar>> ranges;
};

/**
 * @brief Measurement data for each shape detected
 */
struct ShapeMeasurements {
  vector<Point> approx;
  int corners = 0;
  double aspect = 0;
  double circularity = 0;
  int fine_corners = 0; //this is to see if the corners are curved or not
  double solidity = 0; //this is going to be area / hull to combat glare and random blobs as detections
};

/**
 * @brief Data for each object detected
 */
struct Detection {
  /**
   * @brief Object color
   */
  string color_name;

  /**
   * @brief Object shape
   */
  string shape;

  /**
   * @brief Object outline contour
   */
  vector<Point> single_contour;

  /**
   * @brief Bounding box for the object
   */
  Rect box;

  /**
   * @brief Object center point
   */
  Point center;

  /**
   * @brief Object contour measurement data
   */
  ShapeMeasurements measurements;

  /**
   * @brief Largest contour of the object
   */
  int largest_contour = -1;
};

/**
 * @brief Read in color ranges from file
 *
 * @param path File path to read in color ranges from (must be a JSON)
 *
 * @returns Vector of ColorRanges for all colors in the file `path`
 */
inline vector<ColorRange> load_colors(const string& path) {
  vector<ColorRange> colors;
  FileStorage colorFile(path, FileStorage::READ);
  if (!colorFile.isOpened()) {
    cerr << "Could not open color file: " << path << endl;
    return colors;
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
 * @brief Scale `img` to `target_width`
 *
 * @param img Image to resize
 * @param target_width desired width of the resized image
 *
 * @returns resized color image
 */
inline Mat resize_img(const Mat& img, int target_width) {
  if (img.empty()) {
    cout << "Could not read the image" << endl;
    return img;
  }
  Mat resized_img; //to keep all used images the same size and consistent
  double scale = (double)target_width / img.cols;
  resize(img, resized_img, Size(), scale, scale, INTER_AREA);
  return resized_img;
}

/**
 * @brief Mask the HSV image based on color
 *
 * @param hsv_values HSV image
 * @param current_color range for the current color being detected
 */
inline Mat mask_color(const Mat& hsv_values, const ColorRange& current_color) {
  Mat color_detection_range = Mat::zeros(hsv_values.size(), CV_8UC1);

  for (size_t i = 0; i < current_color.ranges.size(); i++){
    const pair<Scalar, Scalar>& r = current_color.ranges[i];
    Mat partial;
    inRange(hsv_values, r.first, r.second, partial); //first is lower bound, second is upper bound
    bitwise_or(color_detection_range, partial, color_detection_range);
  }

  Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
  morphologyEx(color_detection_range, color_detection_range, MORPH_OPEN, kernel);
  morphologyEx(color_detection_range, color_detection_range, MORPH_CLOSE, kernel);
  return color_detection_range;
}

/**
 * @brief Calculate shape measurement data for a contour
 *
 * @param single_contour Contour to measure
 *
 * @returns Measurements for that contour
 */
inline ShapeMeasurements shape_data(const vector<Point>& single_contour) {
  ShapeMeasurements result;

  vector<Point> hull;
  convexHull(single_contour, hull);

  double perimeter = arcLength(hull, true);
  approxPolyDP(hull, result.approx, 0.02 * perimeter, true);
  result.corners = result.approx.size();

  vector<Point> fineApprox;
  approxPolyDP(hull, fineApprox, 0.005 * perimeter, true);
  result.fine_corners = fineApprox.size(); //this is for seeing if there are any curves

  RotatedRect rect = minAreaRect(hull);
  double w = rect.size.width, h = rect.size.height;
  result.aspect = max(w, h) / min(w, h);

  double area = contourArea(hull);
  result.circularity = 4 * CV_PI * area / (perimeter * perimeter);
  result.solidity = contourArea(single_contour) / area;

  return result;
}

/**
 * @brief Determine shape of a contour
 *
 * @param data Shape measurements of a contour to find shape
 *
 * @returns Name of shape of a contour
 */
inline string classify_shape(const ShapeMeasurements& data) {
  if (data.circularity > 0.7 && data.aspect < 1.2 && data.fine_corners >= 8) {
    if (data.aspect < .9)
      return "sphere";
    else
      return "cylinder";
  }
  else if(data.corners == 4) //2D figures
    return "rectangle/square";
  else if (data.corners >= 6) {
      int curvedVotes = 0;

      /* basically, in real testing the limits are much finer, and have a lot more overlap
         so need a way to be able to differentiate between then when the limits are overlapping
         introducing the voting system!
         where depending on how many votes it has, it decides if it's a cylinder, cube, or rect. prism */

      if (data.corners >= 7) //cylinders usually had more than 7 corners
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
 * 
 * @param hsv_values HSV image to search through
 * @param current_color which color to search with
 * @param min_contour_area Only detect objects whose contours have an area greater than this
 * @param min_solidity Only detect objects whose contours have a greater solidity than this
 *
 * @returns a list of detected objects
 */
inline vector<Detection> detect_objects(const Mat& hsv_values, const ColorRange& current_color,
                                       double min_contour_area = 400.0, double min_solidity = 0.88){
  vector<Detection> results;

  Mat color_detection_range = mask_color(hsv_values, current_color);

  vector<vector<Point>> contours;
  findContours(color_detection_range, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

  // loop through the data for the multiple blocks to show at the same time
  for (size_t i = 0; i < contours.size(); i++){
    if (contourArea(contours[i]) < min_contour_area) continue; //this will skip the small specks

    Detection shape_detection;
    shape_detection.single_contour = contours[i];
    shape_detection.box = boundingRect(contours[i]);
    Moments m = moments(contours[i]);
    shape_detection.center = Point(cvRound(m.m10 / m.m00), cvRound(m.m01 / m.m00)); //center of the object in (resized) image pixels
    shape_detection.measurements = shape_data(contours[i]);
    shape_detection.shape = classify_shape(shape_detection.measurements);
    shape_detection.color_name = current_color.name;

    // to combat the glare and objects that aren't actually objects (AKA false detections)
    if (shape_detection.measurements.solidity < min_solidity) continue;

    results.push_back(shape_detection);
  }

  return results;
}

/**
 * @brief Draw detected objects on the raw color image frame
 *
 * @param img Image to draw on
 * @param data Detection data to draw
 * @param detections Number of detections to draw
 * @param detail Information string to print on image
 */
inline void draw_detected_object(Mat& img, const Detection& data, int detections,
                               const string& detail = "") {
  Scalar green_outline(0,255,0);
  polylines(img, data.single_contour, true, green_outline, 2);

  //this is for the circles showing detected corners
  for (unsigned int i = 0; i < data.measurements.approx.size(); i++) {
    circle(img, data.measurements.approx[i], 10, Scalar(255, 0, 0), 1, 8, 0);
  }

  //this marks the center of the detected object
  circle(img, data.center, 4, green_outline, FILLED);

  //this is for a better label output
  string title = data.color_name + " " + data.shape;
  string detail_text = detail;
  if (detail_text.empty()) {
    ostringstream stats;
    stats << "Pixel Center Coords (x,y): (" << data.center.x << ", " << data.center.y << ")";
    detail_text = stats.str();
  }

  int font = FONT_HERSHEY_SIMPLEX;
  int base = 0;
  Size title_size = getTextSize(title, font, 0.6, 2, &base);
  Size detail_size = getTextSize(detail_text, font, 0.4, 1, &base);
  int tagW = max(title_size.width, detail_size.width) + 12;
  int tagH = title_size.height + detail_size.height + 18;

  //tag position
  int tagX = 10;
  int tagY = 10 + detections * (tagH + 6);
  rectangle(img, Rect(tagX, tagY, tagW, tagH), green_outline, FILLED);
  putText(img, title,  Point(tagX + 6, tagY + title_size.height + 5), font, 0.6, Scalar(0, 0, 0), 2);
  putText(img, detail_text, Point(tagX + 6, tagY + tagH - 6), font, 0.4, Scalar(0, 0, 0), 1);
}

}  // namespace csd
