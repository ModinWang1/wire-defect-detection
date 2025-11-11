#ifndef PREPROCESSING_H
#define PREPROCESSING_H

#include <opencv2/opencv.hpp>

/**
 * @brief Preprocesses an image by converting it to grayscale and applying thresholding.
 * 
 * @param image Input image
 * @return std::pair cv::Mat Preprocessed image and contour vector
 */
std::pair<cv::Mat, std::vector<std::vector<cv::Point>>> preprocessImage(const cv::Mat& image);
#endif  // PREPROCESSING_H