#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include "vision/camera.h"
#include "vision/color_analyzer.h"
#include "vision/object_finder.h"
#include "vision/renderer.h"
#include "vision/shape_analyzer.h"

using std::cout, std::endl,  cv::Mat, std::string;

// Compile from the repository root:
// c++ -std=c++17 -Iinclude src/vision/*.cpp -o src/vision/program $(pkg-config --cflags --libs opencv4)
// Run: ./src/vision/program src/vision/detection/testFiles/red-green-cube.jpg

// Was resizeImg(): keeps every frame the same size so the thresholds behave consistently
static Mat resizeToWidth(const Mat& img, int targetWidth)
{
    double scale = static_cast<double>(targetWidth) / img.cols;
    Mat resized;
    cv::resize(img, resized, cv::Size(), scale, scale, cv::INTER_AREA);
    return resized;
}

int main(int argc, char* argv[])
{
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " <image, video, or camera index> [colors.json]" << endl;
        return -1;
    }
    string path = argv[1];
    string colorsPath = (argc > 2) ? argv[2] : "src/vision/detection/colors.json";

    Camera cam(path);
    if (!cam.isOpen()) {
        cout << "Could not open input: " << path << endl;
        return -1;
    }

    ColorAnalyzer colorAnalyzer;
    if (!colorAnalyzer.loadColors(colorsPath)) {
        cout << "No colors loaded" << std::endl;
        return -1;
    }

    ObjectFinder  finder;
    finder.minArea = 500;
    ShapeAnalyzer shapeAnalyzer;
    Renderer      renderer;

    // For debugging purposes
    Mat currentHSV;
    cv::namedWindow("Detected Contours");
    cv::setMouseCallback("Detected Contours", [](int event, int x, int y, int, void* data) {
        if (event == cv::EVENT_LBUTTONDOWN) {
            Mat* hsv = static_cast<cv::Mat*>(data);
            if (!hsv->empty())
                cout << "HSV at (" << x << "," << y << "): " << hsv->at<cv::Vec3b>(y, x) << std::endl;
        }
    }, &currentHSV);

    while (true) {
        Mat frame;
        if (!cam.read(frame)) {
            cout << "No more frames" << std::endl;
            break;
        }
        Mat resized = resizeToWidth(frame, 640);
        cv::cvtColor(resized, currentHSV, cv::COLOR_BGR2HSV);
        Mat display = resized.clone();

        // find every blob, then label each one
        //std::vector<Object> objects = finder.find(resized);
        /*Color filtering in object detection*/
        Mat colorMask = finder.clean(colorAnalyzer.anyColorMask(resized));
        std::vector<Object> objects = finder.findInMask(colorMask, resized.size());

        for (size_t i = 0; i < objects.size(); i++) {
            Detection det;
            det.object = std::move(objects[i]);
            det.color  = colorAnalyzer.analyze(resized, det.object);
            det.shape  = shapeAnalyzer.analyze(resized, det.object);
            renderer.draw(display, det, cv::Point(10, 10 + static_cast<int>(i) * 60));
        }

        // debugging windows
        //cv::imshow("Object mask", finder.makeMask(resized));
        cv::imshow("Object mask", colorMask);
        cv::imshow("Detected Contours", display);

        int k = cv::waitKey(30);   // Wait for a keystroke in the window (this removes the screen if you press a key)
        //changing to wait 30 redisplays the image and catches the key every 30 seconds
        if (k == 's') {
            cv::imwrite("test-colors/red-center.png", resized);
        }
        if (k == 'q' || k == 27) {   // press Esc key to close window
            break;
        }
        if (k == ' ') {
            cv::waitKey(0); //pause until any key is pressed then repeat
        }
    }
    return 0;
}
