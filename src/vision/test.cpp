#include "camera.h"
#include "object_finder.h"

int main() {
    Camera camera(0);
    if (!camera.isOpen()) { std::cerr << "no camera\n"; return 1; }

    ObjectFinder finder;
    cv::Mat frame;

    while (camera.read(frame)) {
        
        for (const Object& obj : finder.find(frame))
        {
            /*Draw rectangles on each perceived object*/
            cv::rectangle(frame, obj.box, {0, 255, 0}, 2);
            /*TODO: Determine the color of the object*/
            /*TODO: Determine the shape of the object*/
            /*TODO: Label the object*/
        }

        cv::imshow("frame", frame);
        cv::imshow("mask", finder.makeMask(frame)); 
        if (cv::waitKey(1) == 27) break;              // Esc
    }
}