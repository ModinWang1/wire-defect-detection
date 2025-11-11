#include <opencv2/opencv.hpp>
#include <iostream>
#include "../include/preprocessing.h"
#include "../include/defects.h"
#include "../include/measurement.h"

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cout << "Usage: wire-defect-detection <image_path>\n";
        std::cout << "Example: Usage: wire-defect-detection wire1.jpg 1\n";
        return 1;
    }

    std::string path = argv[1];
    int image_number = std::atoi(argv[2]);

    cv::Mat image = cv::imread(path);
    if (image.empty()) {
        std::cerr << "Error: can't read image " << path << '\n';
        return 1;
    }

    
    // Preprocess the image
    auto result = preprocessImage(image);

    // Save the processed image and contour vector
    cv::Mat preprocessed_image = result.first;
    std::vector<std::vector<cv::Point>> contours = result.second;

    // Call the measure diameter function
    measureDiameter(image, contours);

    // Call the measure detect defect function and save the defect vector
    std::vector<Defect> defects = detectDefects(image, contours);

    // Save the image with circles around the defect area
    visualizeDefectMasks(image, defects, image_number);

    // Save the image with circles around the defect area and labels
    visualizeDefectMasksWithNames(image, defects, image_number);


    return 0;
}
