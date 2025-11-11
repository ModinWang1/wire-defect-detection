#ifndef DEFECTS_H
#define DEFECTS_H

#include <opencv2/opencv.hpp>
#include <vector>

/**
 * @brief Structure to represent a detected defect in a wire image
 * 
 * This struct holds all the information about a single defect including its location, size, and classification.
 */
struct Defect {
    cv::Point2f center;      ///< Center point of the defect in image coordinates
    cv::Rect boundingBox;    ///< Bounding rectangle that encloses the defect
    std::string type;        ///< Classification of defect: "Pin Hole", "Cut", or "Scratch"
    double area;             ///< Area of the defect in pixels
};

/**
 * @brief Detects and classifies defects in a wire image
 * 
 * This function analyzes a wire image to find three types of defects:
 * - Pin Holes: Small circular dark spots
 * - Cuts: Larger dark spots with irregular shapes
 * - Scratches: Bright spots that arent themselves poart of the other defects
 * 
 * @param image The input BGR wire image
 * @param contours The wire boundary contours
 * @return A vector containing all detected defects with their properties
 */
std::vector<Defect> detectDefects(const cv::Mat& image, const std::vector<std::vector<cv::Point>>& contours);

/**
 * @brief Visualizes detected defects by drawing red ellipses around them
 * 
 * Creates an output image with all defects circled in red and saves it as "defectoutput{image_number}.jpg" in the output directory.
 * 
 * @param image The original wire image
 * @param defects Vector of detected defects
 * @param image_number The image number for output file naming
 */
void visualizeDefectMasks(const cv::Mat& image, const std::vector<Defect>& defects, int image_number);

/**
 * @brief Visualizes defects with labels
 * 
 * Same as visualizeDefectMasks but also adds red text labels showing
 * the defect type Pin Hole, Cut, or Scratch next to each defect.
 * Saves the output as "classifyoutput{image_number}.jpg".
 * 
 * @param image The original wire image
 * @param defects Vector of detected defects
 * @param image_number The image number for output file naming
 */
void visualizeDefectMasksWithNames(const cv::Mat& image, 
                                  const std::vector<Defect>& defects, 
                                  int image_number);

#endif  // DEFECTS_H