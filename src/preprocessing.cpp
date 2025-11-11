#include "../include/preprocessing.h"

// Extract outline of wire and overlay outline on to original image for defect detection
std::pair<cv::Mat, std::vector<std::vector<cv::Point>>> preprocessImage(const cv::Mat& image) {

    // Convert to hsv
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

    // Extract the v channel
    cv::Mat v;
    cv::extractChannel(hsv, v, 2);

    cv::imshow("this is the value channel", v);
    cv::waitKey(0);

    // Heavily blur (Only want the outline of the wire itself so losing detail here is advantageous)
    cv::Mat blurred_v;
    cv::bilateralFilter(v, blurred_v, 15, 40, 50);


    cv::imshow("blurred_v", blurred_v);
    cv::waitKey(0);

    // Threshold to get outline of wire
    cv::Mat blurred_thresh;
    cv::threshold(blurred_v, blurred_thresh, 58, 255, cv::THRESH_BINARY);

    cv::imshow("blurred_thresh", blurred_thresh);
    cv::waitKey(0);

    // Extract contours (really useful for getting the outtermost edge of the wire and ignoring small defects)
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(blurred_thresh, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);

    // Find the largest contour
    if (!contours.empty()) {
        // Sort contours by area in descending order
        std::sort(contours.begin(), contours.end(), 
            [](const std::vector<cv::Point>& a, const std::vector<cv::Point>& b) {
                return cv::contourArea(a) > cv::contourArea(b);
            });
        
        // Keep only the largest contour
        contours = {contours[0]};
    }

    // Draw contours and add to original image to determine our region of interest
    cv::Mat contour_image = cv::Mat::zeros(image.size(), CV_8UC3);
    cv::drawContours(contour_image, contours, -1, cv::Scalar(0, 255, 0), 1);
    cv::Mat result;
    cv::addWeighted(image, 1, contour_image, 0.5, 0, result);

    return std::make_pair(result, contours);
}


