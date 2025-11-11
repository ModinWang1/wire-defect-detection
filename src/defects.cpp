// defects.cpp - Updated version
#include "../include/defects.h"
#include <filesystem>

std::vector<Defect> detectDefects(const cv::Mat& image, const std::vector<std::vector<cv::Point>>& contours) {
    std::vector<Defect> defects;
    
    // Create mask from contours
    cv::Mat mask = cv::Mat::zeros(image.size(), CV_8UC1);
    cv::drawContours(mask, contours, -1, cv::Scalar(255), cv::FILLED);
    
    // Create eroded mask to exclude edges
    cv::Mat eroded_mask;
    cv::Mat erosion_kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(11, 11));
    cv::erode(mask, eroded_mask, erosion_kernel);
    
    // Get wire width at middle
    int middle_y = image.rows / 2;
    int wire_left = image.cols, wire_right = 0;
    for (const auto& contour : contours) {
        for (const auto& point : contour) {
            if (abs(point.y - middle_y) < 5) {
                wire_left = std::min(wire_left, point.x);
                wire_right = std::max(wire_right, point.x);
            }
        }
    }
    int wire_width = wire_right - wire_left;
    
    // Convert to hsv
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

    // Get the value channel for the dark defect detection, the cuts and pin holes
    cv::Mat v; 
    cv::extractChannel(hsv, v, 2);

    // Get the saturation channel for the scratches as they show up very distinctly in the saturation channel
    cv::Mat s;
    cv::extractChannel(hsv, s, 1);
    
    // Create image with uniform background (filled white)
    cv::Mat v_filled = cv::Mat::ones(image.size(), CV_8UC1) * 255;
    v.copyTo(v_filled, mask); 

    cv::Mat v_filled_blurred;
    cv::GaussianBlur(v_filled, v_filled_blurred, cv::Size(3, 3), 0);
    
    // Calculate distance transform for edges
    cv::Mat dist_transform;
    cv::distanceTransform(mask, dist_transform, cv::DIST_L2, 5);
    
    
    // Apply adaptive threshold
    cv::Mat dark_thresh_temp;
    cv::adaptiveThreshold(v_filled_blurred, dark_thresh_temp, 255, 
                        cv::ADAPTIVE_THRESH_GAUSSIAN_C, 
                        cv::THRESH_BINARY_INV, 
                        27,  
                        28); 
    
    // Apply eroded mask to exclude edges from dark defect detection
    cv::Mat dark_thresh = cv::Mat::zeros(image.size(), CV_8UC1);
    dark_thresh_temp.copyTo(dark_thresh, eroded_mask);
    
    
    // Remove noise small noise
    cv::Mat kernel_small = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
    cv::morphologyEx(dark_thresh, dark_thresh, cv::MORPH_OPEN, kernel_small);
    
    // Find dark defect contours
    std::vector<std::vector<cv::Point>> dark_contours;
    cv::findContours(dark_thresh.clone(), dark_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    // Create an exclusion mask for dark defects and the white surrounding
    cv::Mat dark_defect_regions = cv::Mat::zeros(image.size(), CV_8UC1);
    
    // Analyze each dark defect to see if it is large enough and not the edge and to determine if its pinhole or cut
    for (const auto& defect_contour : dark_contours) {
        double area = cv::contourArea(defect_contour);
        if (area < 4) continue;  // Skip tiny noise
        
        cv::Rect bbox = cv::boundingRect(defect_contour);
        cv::Moments m = cv::moments(defect_contour);
        cv::Point2f center(m.m10/m.m00, m.m01/m.m00);
        
        // Additional check: verify the defect is not too close to the edge
        float min_dist_to_edge = dist_transform.at<float>(center.y, center.x);
        if (min_dist_to_edge < 5.5) continue;  // Skip if too close to edge
        
        Defect defect;
        defect.center = center;
        defect.boundingBox = bbox;
        defect.area = area;
        
        // Classify dark defects
        double width_ratio = (double)bbox.width / wire_width;
        double aspect_ratio = (double)bbox.width / bbox.height;
        
        // Check if it's a pinhole: small, circular
        if (width_ratio < 0.15 &&  // Less than 15% of wire width
            aspect_ratio > 0.85 && aspect_ratio < 1.15) {  // Width and length are within 15% of each other (mostly circular)
            defect.type = "Pin Hole";
        } else {
            defect.type = "Cut";
        }
        
        defects.push_back(defect);
        
        // Draw this defect on the exclusion mask
        cv::drawContours(dark_defect_regions, std::vector<std::vector<cv::Point>>{defect_contour}, 
                        -1, cv::Scalar(255), cv::FILLED);
    }
    
    
    // Step 2: Expand the dark defect regions to include bright surrounding (every defect that was presented had this)
    cv::Mat kernel_large = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(50, 50));
    cv::Mat expanded_defect_regions;
    cv::dilate(dark_defect_regions, expanded_defect_regions, kernel_large);
    
    // Create dilated dark defect mask for overlap checking
    // We need all dark regions not just the ones we classified as defects
    cv::Mat all_dark_regions = cv::Mat::zeros(image.size(), CV_8UC1);
    cv::drawContours(all_dark_regions, dark_contours, -1, cv::Scalar(255), cv::FILLED);
    
    // Dilate the dark regions to create a buffer zone
    int dark_defect_buffer = 30;  // How far around dark defects we want to exclude scratches
    cv::Mat dark_buffer_kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, 
                                                          cv::Size(2*dark_defect_buffer+1, 2*dark_defect_buffer+1));
    cv::Mat dilated_dark_zones;
    cv::dilate(all_dark_regions, dilated_dark_zones, dark_buffer_kernel);
    

    // Create search mask that excludes dark defects and their surroundings
    // Use the full mask for scratch detection (not eroded)
    cv::Mat search_mask;
    cv::bitwise_and(mask, ~expanded_defect_regions, search_mask);


    // Step 3: Look for bright areas in the search mask, these will be the scratches
    cv::Mat bright_thresh;
    cv::threshold(s, bright_thresh, 50, 255, cv::THRESH_BINARY_INV);
    
    
    // Apply search mask to exclude areas around dark defects
    cv::Mat scratches;
    bright_thresh.copyTo(scratches, search_mask);
    
    // Clean up scratches
    cv::morphologyEx(scratches, scratches, cv::MORPH_CLOSE, kernel_small);
    
    // Remove very small bright spots that might be noise
    cv::morphologyEx(scratches, scratches, cv::MORPH_OPEN, kernel_small);

    // Merge nearby scratches before finding contours
    cv::Mat merge_kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(35, 35));
    cv::Mat merged_scratches;
    cv::dilate(scratches, merged_scratches, merge_kernel);
    

    // Find scratch contours from the merged image
    std::vector<std::vector<cv::Point>> scratch_contours;
    cv::findContours(merged_scratches.clone(), scratch_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    // How much we want to expand scratches when checking for overlap
    int scratch_buffer = 15;  
    
    for (const auto& scratch_contour : scratch_contours) {
        double area = cv::contourArea(scratch_contour);
        if (area < 16) continue;  // Skip tiny noise
        
        cv::Rect bbox = cv::boundingRect(scratch_contour);
        cv::Moments m = cv::moments(scratch_contour);
        
        // Check if area (zeroth moment) of contour is valid
        if (m.m00 == 0) continue;
        
        cv::Point2f center(m.m10/m.m00, m.m01/m.m00);

        // Check for overlap with dark defect zones
        // We expand the scratch bounding box and see if it touches any dark defect buffer zones
        cv::Rect expanded_bbox(bbox.x - scratch_buffer, 
                             bbox.y - scratch_buffer,
                             bbox.width + 2*scratch_buffer, 
                             bbox.height + 2*scratch_buffer);
        
        // Make sure we don't go outside the image boundaries
        expanded_bbox &= cv::Rect(0, 0, image.cols, image.rows);
        
        // Check if any part of this expanded scratch overlaps with the dark defect zones
        cv::Mat roi = dilated_dark_zones(expanded_bbox);
        if (cv::countNonZero(roi) > 0) {
            // i f scratch is too close then skip it
            continue;  
        }
        
        Defect defect;
        defect.center = center;
        defect.boundingBox = bbox;
        defect.area = area;
        defect.type = "Scratch";
        
        defects.push_back(defect);
    }
    
    return defects;
}


void visualizeDefectMasks(const cv::Mat& image, const std::vector<Defect>& defects, int image_number) {

    cv::Mat vis_image = image.clone();
    
    for (const auto& defect : defects) {
        // Use bounding box dimensions for ellipse
        int width = defect.boundingBox.width + 85;   // padding
        int height = defect.boundingBox.height + 90;
        
       // Draw ellipse with axes based on bounding box
        cv::ellipse(vis_image, 
                   defect.center,                    
                   cv::Size(width/2, height/2),      
                   0,                                 
                   0, 360,                           
                   cv::Scalar(0, 0, 255), 
                   2);
    }
    
    
    // Save
    auto current_path = std::filesystem::current_path();
    auto parent_path = current_path.parent_path().parent_path();
    auto output_path = parent_path / "output";
    if (!std::filesystem::exists(output_path)) {
        std::filesystem::create_directory(output_path);
    }

    std::string filename = "defectoutput" + std::to_string(image_number) + ".jpg";
    cv::imwrite((output_path / filename).string(), vis_image);

    std::cout << "Saved visualization: " << filename << std::endl;
    

}


// Same as before except this one also includes the names of the defects
void visualizeDefectMasksWithNames(const cv::Mat& image, const std::vector<Defect>& defects, int image_number) {

    cv::Mat vis_image = image.clone();
    
    // Draw elilispe around each defect center
    for (const auto& defect : defects) {
        // Use bounding box dimensions for ellipse
        int width = defect.boundingBox.width + 85;   // padding
        int height = defect.boundingBox.height + 90;
        
        // Draw ellipse around defect
        cv::ellipse(vis_image, 
                   defect.center,                    
                   cv::Size(width/2, height/2),      
                   0,                                 
                   0, 360,                           
                   cv::Scalar(0, 0, 255), 
                   2);
        
        
        // Prepare text label with defect type
        std::string label = defect.type;

        label = "Defect: " + label;
        
        // Calculate text position
        cv::Point text_position;
        text_position.x = defect.boundingBox.x + defect.boundingBox.width + 45;  // offset to the right
        text_position.y = defect.center.y + 5;  // centered vertically
        
        // Make sure text doesn't go off the right edge of the image
        cv::Size text_size = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.6, 2, nullptr);
        if (text_position.x + text_size.width > image.cols - 5) {

            // If it would go off edge, place it to the left instead
            text_position.x = defect.boundingBox.x - text_size.width - 70;
        }
        
        
        // Draw the defect type text in red
        cv::putText(vis_image, 
                   label, 
                   text_position,
                   cv::FONT_HERSHEY_SIMPLEX, 
                   0.6,  
                   cv::Scalar(0, 0, 255), 
                   2);
    }
    
    
    // Save the image with classification labels
    auto current_path = std::filesystem::current_path();
    auto parent_path = current_path.parent_path().parent_path();
    auto output_path = parent_path / "output";
    
    if (!std::filesystem::exists(output_path)) {
        std::filesystem::create_directory(output_path);
    }
    
    std::string filename = "classifyoutput" + std::to_string(image_number) + ".jpg";
    cv::imwrite((output_path / filename).string(), vis_image);
    
    std::cout << "Saved classification visualization: " << filename << std::endl;
}