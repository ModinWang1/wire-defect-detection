#include "../include/measurement.h"

void measureDiameter(const cv::Mat& original_image, const std::vector<std::vector<cv::Point>>& contours) {

    // Security checks
    if (original_image.empty()) {
        std::cerr << "Error: Image is empty." << std::endl;
        return;
    }

    if (contours.size() == 0 || contours[0].size() == 0) {
        std::cerr << "Error: Contours are empty or invalid." << std::endl;
        return;
    }

    // Find min and max y values of the wire (could be done using the image height but I think using the contour vector is better)
    int min_y = contours[0][0].y;
    int max_y = contours[0][0].y;

    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            if (point.y < min_y) {
                min_y = point.y;
            }
            if (point.y > max_y) {
                max_y = point.y;
            }
        }
    }

    // Set the y values of our points based on the height of the contour
    int point1_y = min_y + (max_y - min_y) / 5;
    int point2_y = (min_y + max_y) / 2;
    int point3_y = min_y + 4 * (max_y - min_y) / 5;

    // Still need to locate actual points on the contour that correspond to those y values as they may not actually exist on the contour so we check for the closest possible point with that y value
    cv::Point point1, point2, point3;

    int min_diff1 = INT_MAX, min_diff2 = INT_MAX, min_diff3 = INT_MAX;

    for (const auto& point : contours[0]) {
        int diff1 = abs(point.y - point1_y);
        if (diff1 < min_diff1) {
            min_diff1 = diff1;
            point1 = point;
        }

        int diff2 = abs(point.y - point2_y);
        if (diff2 < min_diff2) {
            min_diff2 = diff2;
            point2 = point;
        }

        int diff3 = abs(point.y - point3_y);
        if (diff3 < min_diff3) {
            min_diff3 = diff3;
            point3 = point;
        }
    }

    int diameter1, diameter2, diameter3;

    // Initialize both x values to the same point
    int x1_left = point1.x, x1_right = point1.x;
    int x2_left = point2.x, x2_right = point2.x;
    int x3_left = point3.x, x3_right = point3.x;

    // Loop through the contour vector to get the corresponding x values of the three y values chosen 
     for (const auto& contour : contours) {
        for (const auto& point : contour) {
            // y values for the contours may not line up exactly so if it is within 4 pixels then we can say they line up
            if (abs(point.y - point1.y) < 4) {
                // Checks to see if the x value is smaller in which case it will be the left side of the wire
                if (point.x < x1_left) {
                    x1_left = point.x;
                }
                // If the x value is greater than the right side then we will edit the right side value with the new larger x value (same with every other x value from the the heights we are measuring from)
                if (point.x > x1_right) {
                    x1_right = point.x;
                }
            } else if (abs(point.y - point2.y) < 4) {
                if (point.x < x2_left) {
                    x2_left = point.x;
                }
                if (point.x > x2_right) {
                    x2_right = point.x;
                }
            } else if (abs(point.y - point3.y) < 4) {
                if (point.x < x3_left) {
                    x3_left = point.x;
                }
                if (point.x > x3_right) {
                    x3_right = point.x;
                }
            }
        }
    }

    diameter1 = x1_right - x1_left;
    diameter2 = x2_right - x2_left;
    diameter3 = x3_right - x3_left;

    // Display the measurements on the image
    cv::Mat display_image = original_image.clone();

    cv::putText(display_image, "Diameter: " + std::to_string(diameter1) + " pixels", cv::Point(x1_right + 25, point1.y + 3), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 1);
    cv::line(display_image, cv::Point(x1_left - 12, point1.y), cv::Point(x1_left, point1.y), cv::Scalar(0, 0, 255), 3);
    cv::line(display_image, cv::Point(x1_right, point1.y), cv::Point(x1_right + 12, point1.y), cv::Scalar(0, 0, 255), 3);

    cv::putText(display_image, "Diameter: " + std::to_string(diameter2) + " pixels", cv::Point(x2_right + 25, point2.y + 3), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 1);
    cv::line(display_image, cv::Point(x2_left - 12, point2.y), cv::Point(x2_left, point2.y), cv::Scalar(0, 0, 255), 3);
    cv::line(display_image, cv::Point(x2_right, point2.y), cv::Point(x2_right + 12, point2.y), cv::Scalar(0, 0, 255), 3);

    cv::putText(display_image, "Diameter: " + std::to_string(diameter3) + " pixels", cv::Point(x3_right + 25, point3.y + 3), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 0, 255), 1);
    cv::line(display_image, cv::Point(x3_left - 12, point3.y), cv::Point(x3_left, point3.y), cv::Scalar(0, 0, 255), 3);
    cv::line(display_image, cv::Point(x3_right, point3.y), cv::Point(x3_right + 12, point3.y), cv::Scalar(0, 0, 255), 3);

    auto current_path = std::filesystem::current_path();
    auto parent_path = current_path.parent_path().parent_path();
    auto output_path = parent_path / "output";
    if (!std::filesystem::exists(output_path)) {
        std::filesystem::create_directory(output_path);
    }

    cv::imshow("blurred_v", display_image);
    cv::waitKey(0);

    cv::imwrite((output_path / "diameteroutput.jpg").string(), display_image);
    std::cout << "Saved diameteroutput.jpg: " << output_path << std::endl;
}