#include <bits/stdc++.h>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv4/opencv2/opencv.hpp>
using namespace std;
using namespace cv;


struct ColorRange{
    /* this struct is going to have all colors with respective HSV ranges for obj ident */
    string name; 
    vector<pair<Scalar, Scalar>> ranges; //this is for the upper and lower bounds for color ranges
};

struct ShapeMeasurements {
    vector<Point> approx;
    int numCorners;
    double aspect;
    double circularity;
    int fineCorners; //this is to see if the corners are curved or not
    double solidity; //this is going to be area / hull to combat glare and random blobs as detections
};

struct Detection {
    // vector<string> colorName;
    string colorName;
    string shape;
    vector<Point> singleContour;  //the outline to draw
    Rect box;
    Point center;
    ShapeMeasurements measurements;  // for the debug line
    int largestContour;
};

vector<ColorRange> loadColors(const string& path){ //NEED TO REDO
    vector<ColorRange> colors;
    FileStorage colorFile(path, FileStorage::READ);
    if (!colorFile.isOpened()) {
        cerr << "Could not open file " << endl;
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

Mat resizeImg(const Mat& img, int targetWidth){
    if(img.empty()){
        cout << "Could not read the image" << endl;
        return img;
    }
    Mat resized_img; //to keep all used images the same size and consistent
    double scale = (double)targetWidth / img.cols;
    resize(img, resized_img, Size(), scale, scale, INTER_AREA);
    return resized_img;
}

Mat loadImg(const string& image_path){
    Mat img = imread(image_path, IMREAD_COLOR);
    if(img.empty()){
        cout << "Could not read the image" << endl;
        return img;
    }
    return img; 
}

Mat maskBasedOnColor(const Mat& hsv_values, const ColorRange& currentColor){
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

ShapeMeasurements shapeData(const vector<Point>& singleContour){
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

string classifyShape(const ShapeMeasurements& data){
    if (data.circularity > 0.7 && data.aspect < 1.2 && data.fineCorners >= 8){
        if (data.aspect < .9){
            return "sphere";
        }else{
            return "cylinder";
        }
    }else if(data.numCorners == 4){ //2D figures
        return "rectangle/square";
    }else if (data.numCorners >= 6){
        int curvedVotes = 0;
        /*
        basically, in real testing the limits are much finer, and have a lot more overlap

        so need a way to be able to differentiate between then when the limits are overlapping
        introducing the voting system! 
        where depending on how many votes it has, it decides if it's a cylinder, cube, or rect. prism 
        */
        if (data.numCorners >= 7){ //cylinders usually had more than 7 corners
            curvedVotes++;
        }      
        if (data.circularity >= 0.895){
            curvedVotes++;
        }
        if (data.aspect < 1.56){
            curvedVotes++;
        }

        if (curvedVotes >= 2) {
            return "cylinder";
        } else if (data.aspect < 1.2) {
            return "cube";
        } else {
            return "rect. prism";
        }

        // if (data.fineCorners <= 13){
        //     //means it has straight lines and barely any curves
        //     if (data.aspect < 1.2){
        //         return "cube";
        //     }else{
        //         return "rect. prism";
        //     }  
        // }else{
        //     return "cylinder";
        // }
    }else{
        return  "unknown";
    }
}

// vector<Detection> objectDetected(const Mat& hsv_values, const vector<ColorRange>& colors ){
//     //this will be combining the findLargestCountour and detectObject for multicolored blocks

// } 

vector<Detection> detectObjects(Mat& hsv_values, const ColorRange& currentColor){
    vector<Detection> results;

    Mat colorDetectionRange = maskBasedOnColor(hsv_values, currentColor);

    vector<vector<Point>> contours;
    findContours(colorDetectionRange, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    // int largestIndex = findLargestContour(contours, 300); //300 is absolute min area
    // if (largestIndex == -1){
    //     return result; //nothing was found that was this color basically
    // }

    //we need to loop through the data for the multiple blocks to show at the same time
    for (size_t i = 0; i < contours.size(); i++){
        //
        if (contourArea(contours[i]) < 400){
            continue; //this will skip the small specks
        }

        Detection shapeDetection;
        shapeDetection.singleContour = contours[i];
        shapeDetection.box = boundingRect(contours[i]);
        Moments m = moments(contours[i]);
        shapeDetection.center = Point(m.m10 / m.m00, m.m01 / m.m00);
        shapeDetection.measurements = shapeData(contours[i]);
        shapeDetection.shape = classifyShape(shapeDetection.measurements);
        shapeDetection.colorName = currentColor.name;
        //need to combat the glare and objects that aren't actually objects (AKA false detections)
        if (shapeDetection.measurements.solidity < 0.88){
            continue; //basically skip the false detections
        }


        results.push_back(shapeDetection);
    }

    return results;
    //now for adding the data to the result!
    // result.largestContour = largestIndex; //we aren't using largestContour anymore
    // result.singleContour = contours[largestIndex];
    // result.box = boundingRect(result.singleContour);

    // Moments m = moments(result.singleContour);
    // result.center = Point(m.m10 / m.m00, m.m01 / m.m00);

    // result.measurements = shapeData(result.singleContour);
    // result.shape = classifyShape(result.measurements);
    // result.colorName = currentColor.name;

    // return true;
     
}

void drawDetectedObject(Mat& img, const Detection& data, int numDetections){
    //
    Scalar greenOutline(0,255,0);
    // drawContours(img, vector<vector<Point>>{data.singleContour}, 0, greenOutline, 2);
    polylines(img, data.singleContour, true, greenOutline, 2);    

    //this is for the circles showing detected corners
    for (unsigned int i =0; i<data.measurements.approx.size(); i++){
        circle(img, data.measurements.approx[i], 10, Scalar(255, 0, 0), 1, 8, 0);
    }

    //this marks the center of the detected object
    circle(img, data.center, 4, greenOutline, FILLED);

    //this is for a better label output 
    string title = data.colorName + " " + data.shape;
    ostringstream stats;

    //the line below can be commented out when NOT debugging
    // stats << fixed << setprecision(2) << "# of corners: " << data.measurements.numCorners << "  aspect: " << data.measurements.aspect << " circ: " << data.measurements.circularity << " fine cont.: " << data.measurements.fineCorners << " solid? " << data.measurements.solidity;
    
    string detail = stats.str();
    int font = FONT_HERSHEY_SIMPLEX;
    int base = 0;
    Size titleSize  = getTextSize(title,  font, 0.6, 2, &base);
    Size detailSize = getTextSize(detail, font, 0.4, 1, &base);
    int tagW = max(titleSize.width, detailSize.width) + 12;
    int tagH = titleSize.height + detailSize.height + 18;

    //tag position
    int tagX = 10;
    int tagY = 10 + numDetections * (tagH + 6);
    rectangle(img, Rect(tagX, tagY, tagW, tagH), greenOutline, FILLED);
    putText(img, title,  Point(tagX + 6, tagY + titleSize.height + 5), font, 0.6, Scalar(0, 0, 0), 2);
    putText(img, detail, Point(tagX + 6, tagY + tagH - 6), font, 0.4, Scalar(0, 0, 0), 1);
}

/*

HOW TO RUN THIS:
$ g++ object-identification.cpp -o vision $(pkg-config --cflags --libs opencv4)
$ ./vision

with new main it's
$ g++ object-identification.cpp -o vision $(pkg-config --cflags --libs opencv4)
$ ./vision test-colors/red-cyl.jpg

*/
int main(int argc, char* argv[]){
    // string image_path = samples::findFile("test-colors/red-cyl.jpg");
    // Mat img = loadImg("test-colors/red-cyl.jpg");
    // if (img.empty()){
    //     return -1;
    // }
    // Mat resized_img = resizeImg(img, 640);
    if (argc < 2) {
        cout << "Usage: ./vision <image or video path>" << endl;
        return -1;
    }
    string path = argv[1];

    // treat these extensions as video, everything else as an image
    bool isCamera = !path.empty() && all_of(path.begin(), path.end(), ::isdigit);
    bool isStream = path.rfind("http://", 0) == 0;
    bool isVideo  = isCamera || isStream || path.find(".mp4") != string::npos;
    // bool isLive = path.find

    VideoCapture cap(0);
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

    String shape = "";
    // int corners = 0;

    //this is for debugging purposes
    Mat currentHSV;
    namedWindow("Detected Contours");
    setMouseCallback("Detected Contours", [](int event, int x, int y, int, void* data) {
        if (event == EVENT_LBUTTONDOWN) {
            Mat* hsv = static_cast<Mat*>(data);
            if (!hsv->empty())
                cout << "HSV at (" << x << "," << y << "): " << hsv->at<Vec3b>(y, x) << endl;
        }
    }, &currentHSV);

    while (true){
        Mat frame;
        if (isVideo) {
            cap >> frame;
            if (frame.empty()) {
                if (isStream || isCamera) {
                    cout << "Stream lost" << endl;
                    break;
                }
                cap.set(CAP_PROP_POS_FRAMES, 0); // loop the mp4 file
                continue;
            }
        } else {
            frame = stillImage;
        }
        Mat resized_img = resizeImg(frame, 640);


        Mat hsv_values;
        cvtColor(resized_img, hsv_values, COLOR_BGR2HSV);
        
        hsv_values.copyTo(currentHSV); //for debugging purposes

        Mat displayImage = resized_img.clone();

        int k = waitKey(30); // Wait for a keystroke in the window (this removes the screen if you press a key)
        //changing to wait 30 redisplays the image and catches the key every 30 seconds

        if (k == 's'){
            imwrite("test-colors/red-center.png", resized_img);
        }
        if (k == 'q' || k == 27){ //this is basically making the window quit, key 27 is the esc key
            break;
        }
        if (k == ' ') {
            waitKey(0);//pause until any key is pressed then repeat
        }
        
        //this is for the range detection
        // Mat range1;
        // Mat range2;
        // Mat colorDetectionRange;
        // Scalar lower_bound1(0, 70, 50);  // Lower H, S, V
        // Scalar upper_bound1(10, 255, 255);  // Upper H, S, V
        // Scalar lower_bound2(170, 70, 50);
        // Scalar upper_bound2(179, 255, 255);
        // inRange(hsv_values, lower_bound1, upper_bound1, range1);
        // inRange(hsv_values, lower_bound2, upper_bound2, range2);
        // bitwise_or(range1, range2, colorDetectionRange);
        
        for (size_t i = 0; i < colors.size(); i++) {
            ColorRange& color = colors[i]; //will change to i once more colors are added
            // mask → contours → shape → label, for this color
        }       
        
        // for (size_t i=0; i< colors.size(); i++){
        //     Detection det;
        //     if (detectObject(hsv_values, colors[i], det)){
        //         drawDetectedObject(displayImage, det);
        //     }
        // }
        int numDetections = 0;
        for (size_t i=0; i < colors.size(); i++){
            vector<Detection> shapesDetected = detectObjects(hsv_values, colors[i]);
            for (size_t j=0; j < shapesDetected.size(); j++){
                drawDetectedObject(displayImage, shapesDetected[j], numDetections);
                numDetections++;
            }
        }

        //these two imshows are for debugging purposes
        // imshow("HSV Value: ", hsv_values);
        // imshow("Display window", resized_img);
        // imshow("Detected range: ", maskBasedOnColor(hsv_values, colors[0]));
        imshow("Detected Contours", displayImage);
    }
    return 0;
}
