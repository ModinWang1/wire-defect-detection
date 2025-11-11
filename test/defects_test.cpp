#include <iostream> // Include the iostream library for standard input/output
#include "../src/preprocessing.cpp"
#include <opencv2/opencv.hpp>
#include "../include/defects.h"

int main(int argc, char** argv) {

    if (argc < 2) {
        std::cout << "Usage: wire-defect-detection <image_path>\n";
        return 1;
    }
    
    std::string path = argv[1];

    cv::Mat image = cv::imread(path);

    // Check if the image was loaded successfully
    if (image.empty()) {
        std::cerr << "Failed to load test image." << std::endl;
        return 1;
    }
    
    // Preprocess the image
    auto result = preprocessImage(image);
    cv::Mat preprocessed_image = result.first;
    std::vector<std::vector<cv::Point>> contours = result.second;

    // Display the original and preprocessed images
    cv::imshow("Original Image", image);
    cv::imshow("Preprocessed Image", preprocessed_image);
    cv::waitKey(0);

    std::vector<Defect> defects = detectDefects(image, contours);

    visualizeDefectMasks(image, defects, 1);

    visualizeDefectMasksWithNames(image, defects, 1);


    return 0;
}