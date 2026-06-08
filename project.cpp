#include <iostream>
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <algorithm>
#include <windows.h>
#include <fstream>
#include <vector>
#include <queue>
#include <cmath>

#define MAX_PATH 260

// File Loading Utilities 

std::string openFileDialog()
{
    char filename[MAX_PATH] = {0};
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = "Image Files\0*.bmp;*.jpg;*.png;*.jpeg\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "bmp";

    if (GetOpenFileNameA(&ofn))
    {
        return std::string(filename);
    }
    return "";
}

cv::Mat find_image() {
    std::string imagePath = openFileDialog();
    if (imagePath.empty()) {
        std::cout << "No image was selected. Exiting..." << std::endl;       
        return cv::Mat();
    }

    cv::Mat src = cv::imread(imagePath, cv::IMREAD_COLOR);
    if (src.empty()) {
        std::cout << "Failed to load the image. It might be corrupted." << std::endl;
        return cv::Mat();
    }
    return src;
}

// Custom Filtering 

cv::Mat median_filter_mat(cv::Mat src) {
    cv::Mat dst = cv::Mat::zeros(src.size(), src.type());
    
    
    for(int i = 1; i < src.rows - 1; i++) {
        for(int j = 1; j < src.cols - 1; j++) {
            std::vector<uchar> window;
            for(int u = -1; u <= 1; u++) {
                for(int v = -1; v <= 1; v++) {
                    window.push_back(src.at<uchar>(i + u, j + v));
                }
            }        
            std::sort(window.begin(), window.end());
            dst.at<uchar>(i, j) = window[4]; 
        }
    }
    return dst;
}

// Custom Thresholding 

int* compute_histogram(cv::Mat src) {
    int* hist = new int[256]{0};
    for (int r = 0; r < src.rows; r++) {
        for (int c = 0; c < src.cols; c++) {
            hist[src.at<uchar>(r, c)]++;
        }
    }
    return hist;
}

cv::Mat treshold_comp_mat(cv::Mat src, int error) {
    cv::Mat dst = cv::Mat::zeros(src.size(), CV_8UC1);
    int* hist = compute_histogram(src);
    
    for (int i = 0; i < 15; i++) {
        hist[i] = 0; 
    }
    
    int Imin = 255;
    int Imax = 0;
    for (int i = 0; i < 256; i++) {
        if (hist[i] > 0) {
            if (i < Imin) Imin = i;
            if (i > Imax) Imax = i;
        }
    }
    
    int t1;
    int t2 = (Imin + Imax) / 2;

    do {
        t1 = t2; 
        long long sum1 = 0, count1 = 0;
        long long sum2 = 0, count2 = 0;

        for (int i = 0; i <= 255; i++) {
            if (i <= t2) {
                sum1 += i * hist[i]; 
                count1 += hist[i];   
            } else {
                sum2 += i * hist[i];
                count2 += hist[i];  
            }
        }

        int u1 = (count1 > 0) ? (sum1 / count1) : 0;
        int u2 = (count2 > 0) ? (sum2 / count2) : 0;
        t2 = (u1 + u2) / 2;

    } while (std::abs(t2 - t1) >= error);

    for (int r = 0; r < src.rows; r++) {
        for (int c = 0; c < src.cols; c++) {
            if (src.at<uchar>(r, c) > t2) {
                dst.at<uchar>(r, c) = 255; 
            } else {
                dst.at<uchar>(r, c) = 0;
            }
        }
    }
    
    delete[] hist;
    return dst;
}

// Morphological Operations 

unsigned char data4[3][3] = {
    0, 1, 0,
    1, 1, 1,
    0, 1, 0
};

unsigned char data8[3][3] = {
    1, 1, 1,
    1, 1, 1,
    1, 1, 1
};

cv::Mat erosion_mat(cv::Mat image, int n, int ways) {
    unsigned char (*elem)[3] = (ways == 4) ? data4 : data8;
    cv::Mat current = image.clone();
    
    if (n > 0) {
        cv::Mat buf = cv::Mat::zeros(image.rows, image.cols, CV_8UC1);

        for (int k = 0; k < n; k++) {
            for (int i = 0; i < image.rows; i++) {
                for (int j = 0; j < image.cols; j++) {
                    uchar min_val = 255; 
                    
                    for (int ki = -1; ki <= 1; ki++) {
                        for (int kj = -1; kj <= 1; kj++) {
                            if (elem[ki + 1][kj + 1] == 1) {
                                int row = i + ki;
                                int col = j + kj;
                                
                                if (row >= 0 && row < current.rows && col >= 0 && col < current.cols) {
                                    uchar pixel_val = current.at<uchar>(row, col);
                                    if (pixel_val < min_val) {
                                        min_val = pixel_val;
                                    }    
                                } else {
                                    min_val = 0;
                                }
                            }
                        }
                    }
                    buf.at<uchar>(i, j) = min_val;   
                }
            }
            buf.copyTo(current); 
        }
    }
    return current;
}

cv::Mat dilation_mat(cv::Mat image, int n, int ways) {
    unsigned char (*elem)[3] = (ways == 4) ? data4 : data8;
    cv::Mat current = image.clone();
    cv::Mat buf = cv::Mat::zeros(image.rows, image.cols, CV_8UC1);

    for (int k = 0; k < n; k++) {
        for (int i = 0; i < image.rows; i++) {
            for (int j = 0; j < image.cols; j++) {
                uchar max_val = 0;
                
                for (int ki = -1; ki <= 1; ki++) {
                    for (int kj = -1; kj <= 1; kj++) {
                        if (elem[ki + 1][kj + 1] == 1) {
                            int row = i + ki;
                            int col = j + kj;
                            
                            if (row >= 0 && row < current.rows && col >= 0 && col < current.cols) {
                                uchar pixel_val = current.at<uchar>(row, col);
                                if (pixel_val > max_val) {
                                    max_val = pixel_val;
                                }    
                            }
                        }
                    }
                }
                buf.at<uchar>(i, j) = max_val;   
            }
        }
        current = buf.clone(); 
    }
    return buf;
}

// Connected Components 

bool label(cv::Mat& img, int start_i, int start_j, int r, int g, int b, int min_area, int cx, int cy, float max_radius) 
{
    std::queue<std::pair<int, int>> q;
    std::vector<std::pair<int, int>> blob_pixels; 
    
    q.push({start_i, start_j});
    img.at<cv::Vec3b>(start_i, start_j) = cv::Vec3b(r, g, b);
    blob_pixels.push_back({start_i, start_j});

    int dx[] = {-1, 1, 0, 0};
    int dy[] = {0, 0, -1, 1};

    bool in_skull_zone = false;

    while (!q.empty()) 
    {
        int i = q.front().first;
        int j = q.front().second;
        q.pop();

        float dist = std::sqrt(std::pow(i - cy, 2) + std::pow(j - cx, 2));
        
        if (dist > max_radius) {
            in_skull_zone = true;
        }

        for (int k = 0; k < 4; k++) 
        {
            int ni = i + dx[k];
            int nj = j + dy[k];

            if (ni >= 0 && ni < img.rows && nj >= 0 && nj < img.cols) 
            {
                if (img.at<cv::Vec3b>(ni, nj)[0] == 255 && 
                    img.at<cv::Vec3b>(ni, nj)[1] == 255 && 
                    img.at<cv::Vec3b>(ni, nj)[2] == 255) 
                {
                    img.at<cv::Vec3b>(ni, nj) = cv::Vec3b(r, g, b); 
                    q.push({ni, nj}); 
                    blob_pixels.push_back({ni, nj});
                }
            }
        }
    }

    if (blob_pixels.size() < min_area || in_skull_zone) 
    {
        for (auto p : blob_pixels) 
        {
            img.at<cv::Vec3b>(p.first, p.second) = cv::Vec3b(0, 0, 0);
        }
        return false; 
    }
    
    return true; 
}

cv::Mat fourConn(cv::Mat& img) 
{
    int r = 0, g = 255, b = 0;    int cells = 0;
    
    int min_area = 150; 
    
    int cx = img.cols / 2;
    int cy = img.rows / 2;
    
    float max_radius = std::min(cx, cy) * 0.80f; 

    for(int i = 0; i < img.rows; i++) 
    {
        for(int j = 0; j < img.cols; j++) 
        {
            cv::Vec3b intensity = img.at<cv::Vec3b>(i,j);
            
            if(intensity.val[0] == 255 && intensity.val[1] == 255 && intensity.val[2] == 255) 
            {
                if (label(img, i, j, r, g, b, min_area, cx, cy, max_radius)) 
                {
                    cells++;
                    r = (r + 100) % 255;
                    g = (g + 70) % 255;
                    b = (b + 30) % 255;
                }
            }
        }
    }

    std::cout << "\n\nNumber of significant tumors found = " << cells << std::endl;
    return img;
}



int main()
{
    // Load Image
    cv::Mat img = find_image();
    if (img.empty()) return -1;
    cv::imshow("1. Original Image", img);

    // Convert to Grayscale
    cv::Mat gray(img.size(), CV_8UC1);
    cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);

    // Noise Reduction
    cv::Mat blurred = median_filter_mat(gray);
    cv::imshow("2. Median Filtered", blurred);

    // Thresholding
    cv::Mat binary = treshold_comp_mat(blurred, 2);
    cv::imshow("3. Binarized", binary);

    // Morphological Opening 
    // Erode first to shrink and break thin lines
	int iterations = 6;
    cv::Mat eroded = erosion_mat(binary, iterations, 8); 
    cv::Mat cleaned = dilation_mat(eroded, iterations, 8); 
    cv::imshow("4. Morphologically Cleaned", cleaned);


	
    //Connected Components Mark and Count
    cv::Mat colorOutput;
    cv::cvtColor(cleaned, colorOutput, cv::COLOR_GRAY2BGR);
    
    cv::Mat finalOutput = fourConn(colorOutput);
    cv::imshow("5. Detected Tumors", finalOutput);

    //  Create a Binary Mask from the Filtered Tumors
    cv::Mat final_binary_mask = cv::Mat::zeros(finalOutput.size(), CV_8UC1);
    for (int i = 0; i < finalOutput.rows; i++) {
        for (int j = 0; j < finalOutput.cols; j++) {
            cv::Vec3b pixel = finalOutput.at<cv::Vec3b>(i, j);
            if (pixel[0] > 0 || pixel[1] > 0 || pixel[2] > 0) {
                final_binary_mask.at<uchar>(i, j) = 255;
            }
        }
    }

    //extract the Tumor Contour
    //erode the final filtered mask!
    cv::Mat eroded_mask = erosion_mat(final_binary_mask, 1, 8); 
    cv::Mat contour;
    cv::absdiff(final_binary_mask, eroded_mask, contour); 

    //Overlay the Contour 
    cv::Mat contoured_output = img.clone(); 

    for (int i = 0; i < contour.rows; i++) 
    {
        for (int j = 0; j < contour.cols; j++) 
        {
            if (contour.at<uchar>(i, j) == 255) 
            {
                
                contoured_output.at<cv::Vec3b>(i, j) = cv::Vec3b(0, 0, 255); 
                
                if (i > 0 && i < contour.rows - 1 && j > 0 && j < contour.cols - 1) {
                    contoured_output.at<cv::Vec3b>(i-1, j) = cv::Vec3b(0, 0, 255);
                    contoured_output.at<cv::Vec3b>(i+1, j) = cv::Vec3b(0, 0, 255);
                    contoured_output.at<cv::Vec3b>(i, j-1) = cv::Vec3b(0, 0, 255);
                    contoured_output.at<cv::Vec3b>(i, j+1) = cv::Vec3b(0, 0, 255);
                }
            }
        }
    }

    cv::imshow("6. Final Contoured Result", contoured_output);
    std::cout << "\nPress any key to exit...";
    cv::waitKey(0);
    return 0;
}