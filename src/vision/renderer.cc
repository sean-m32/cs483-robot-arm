#include <opencv2/imgproc.hpp>
#include "vision/renderer.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
using cv::Point, cv::Moments, cv::Scalar,
cv::polylines, cv::circle, cv::Size,
std::string, std::ostringstream;

// Moved out of detectObject()
// Determines the 'center' of an object
Point Renderer::centerOf(const Object& obj) const
{
    Moments m = cv::moments(obj.contour);
    if (m.m00 == 0) { // divide by zero liability
        return Point(obj.box.x + obj.box.width / 2, obj.box.y + obj.box.height / 2);
    }
    return Point(static_cast<int>(m.m10 / m.m00), static_cast<int>(m.m01 / m.m00));
}

// Draws an object once it has been detected
/*  
*/
void Renderer::draw(cv::Mat& img, const Detection& det, cv::Point tagOrigin) const
{
    Scalar greenOutline(0, 255, 0);
    // drawContours(img, vector<vector<Point>>{data.singleContour}, 0, greenOutline, 2);
    const ShapeMeasurements& meas = det.shape.measurements;

    polylines(img, det.object.contour, true, greenOutline, 2);

    // this is for circles showing detected corners
    for (const Point& corner : meas.approx) {
        circle(img, corner, 10, Scalar(255, 0, 0), 1, 8, 0);
    }

    // this marks the center of the detected object
    circle(img, centerOf(det.object), 4, greenOutline, cv::FILLED);

    // this is for a better label output
    string title = det.color.name + " " + det.shape.name;
    ostringstream stats;
    stats << std::fixed << std::setprecision(2)
        << "# of corners: " << meas.numCorners
          << "  aspect: " << meas.aspect
          << " circ: " << meas.circularity
          << " fine corners: " << meas.fineCorners
          << " conf: " << det.color.confidence;
    string detail = stats.str();
    int font = cv::FONT_HERSHEY_SIMPLEX;
    int base = 0;
    Size titleSize  = cv::getTextSize(title,  font, 0.6, 2, &base);
    Size detailSize = cv::getTextSize(detail, font, 0.4, 1, &base);
    int tagW = std::max(titleSize.width, detailSize.width) + 12;
    int tagH = titleSize.height + detailSize.height + 18;

    //tag position
    int tagX = tagOrigin.x;
    int tagY = tagOrigin.y;
    cv::rectangle(img, cv::Rect(tagX, tagY, tagW, tagH), greenOutline, cv::FILLED);
    cv::putText(img, title,  Point(tagX + 6, tagY + titleSize.height + 5), font, 0.6, Scalar(0, 0, 0), 2);
    cv::putText(img, detail, Point(tagX + 6, tagY + tagH - 6), font, 0.4, Scalar(0, 0, 0), 1);
}