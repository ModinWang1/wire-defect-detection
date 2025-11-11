#ifndef MEASUREMENT_H
#define MEASUREMENT_H

#include <opencv2/opencv.hpp>
#include <filesystem>

/**
 * @brief Measures width of contour at three different points on and saves the modified image
 * 
 * @param image Input image
 * @return void
 */
void measureDiameter(const cv::Mat& original_image, const std::vector<std::vector<cv::Point>>& contours);

#endif  // MEASUREMENT_H