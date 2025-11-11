#include "../include/preprocessing.h"
#include <opencv2/opencv.hpp>

int main(int argc, char** argv) {

    if (argc < 2) {
        std::cout << "Usage: wire-defect-detection <image_path>\n";
        return 1;
    }
    
    std::string path = argv[1];
    // Load a test image
    // "../../images/Cut.bmp"
    // "../../images/Pin-Hole_and_cut.bmp"
    // "../../images/Pin-Hole.bmp"
    // "../../images/Scratches.bmp"
    cv::Mat image = cv::imread(path);

    // Check if the image was loaded successfully
    if (image.empty()) {
        std::cerr << "Failed to load test image." << std::endl;
        return 1;
    }
    /*
    
    
    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

        // Denoise the image using a Gaussian filter
    cv::Mat blurred_gray;
    cv::GaussianBlur(gray, blurred_gray, cv::Size(5, 5), 1.5);

    cv::Mat thresh;
    cv::threshold(blurred_gray, thresh, 205, 255, cv::THRESH_TOZERO);

    cv::Mat thresh_original;
    cv::threshold(gray, thresh_original, 205, 255, cv::THRESH_TOZERO);

    // Display the results
    cv::imshow("Original Image", image);
    cv::imshow("Denoised Image", blurred_gray);
    cv::imshow("Thresholded Image", thresh);
    cv::imshow("Original Threshholded", thresh_original);
    cv::waitKey(0);


    // Compare the thresholded image with the original image
    cv::Mat diff;
    cv::absdiff(image, cv::Scalar(0, 0, 0), diff);
    cv::threshold(diff, diff, 0, 255, cv::THRESH_BINARY);

    // Display the results
    cv::imshow("Difference Image", diff);
    cv::waitKey(0);
    */
    
    // Preprocess the image
    auto result = preprocessImage(image);
    cv::Mat preprocessed_image = result.first;
    std::vector<std::vector<cv::Point>> contours = result.second;

    // Display the original and preprocessed images
    cv::imshow("Original Image", image);
    cv::imshow("Preprocessed Image", preprocessed_image);
    cv::waitKey(0);


    return 0;
}