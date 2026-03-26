#include "encryption.h"
#include <iostream>

// Constructor implementation
ImageEncryptionSystem::ImageEncryptionSystem(double cp1, double cp2, double ic1, double ic2)
    : control_param_1(cp1), control_param_2(cp2), 
      init_condition_1(ic1), init_condition_2(ic2),
      main_plcm(new PLCM(0.37, 0.2)), diffusion_seed(0) {
}

// Generate PLCM parameters
std::pair<std::pair<double, double>, std::pair<double, double>> 
ImageEncryptionSystem::generate_plcm_params(PLCM& main_plcm) {
    double x = main_plcm.get_x();
    
    double p1 = x;
    x = main_plcm.single_iterate(x);
    double x1 = x;
    x = main_plcm.single_iterate(x);
    double p2 = x;
    x = main_plcm.single_iterate(x);
    double x2 = x;
    main_plcm.set_x(x);
    
    return std::make_pair(std::make_pair(p1, x1), std::make_pair(p2, x2));
}

void ImageEncryptionSystem::confusion_operation(cv::Mat& image_channel, int seed) {
    int rows = image_channel.rows;
    int cols = image_channel.cols;
    cv::Mat temp = image_channel.clone();  // Input
    cv::Mat result = cv::Mat::zeros(image_channel.size(), CV_8U);  // Output
    
    const int P = 3;
    const int Q = 11;
    
    // For each source pixel at (r, c)
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            // Calculate destination position
            int new_r = (r + P * c) % rows;
            int new_c = (Q * r + (P * Q + 1) * c) % cols;
            
            // Copy pixel to destination (may overwrite previous)
            result.at<std::uint8_t>(new_r, new_c) = temp.at<std::uint8_t>(r, c);
        }
    }
    
    image_channel = result;
}

void ImageEncryptionSystem::inverse_confusion_operation(cv::Mat& confused_channel, 
                                                        cv::Mat& output_channel, int seed) {
    int rows = confused_channel.rows;
    int cols = confused_channel.cols;
    cv::Mat temp = confused_channel.clone();
    output_channel = cv::Mat::zeros(confused_channel.size(), CV_8U);
    
    const int P = 3;
    const int Q = 11;
    const int PQ_PLUS_1 = P * Q + 1;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int new_r = ((PQ_PLUS_1 * r - P * c) % rows + rows) % rows;
            int new_c = ((-Q * r + c) % cols + cols) % cols;
            
            output_channel.at<std::uint8_t>(new_r, new_c) = temp.at<std::uint8_t>(r, c);
        }
    }
}

void ImageEncryptionSystem::diffusion_operation(cv::Mat& image_channel, 
                                                const std::vector<uint8_t>& byte_sequence) {
    int rows = image_channel.rows;
    int cols = image_channel.cols;
    int seq_idx = 0;
    
    cv::Mat result = cv::Mat::zeros(image_channel.size(), CV_8U);
    
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            uint8_t original_pixel = image_channel.at<uint8_t>(i, j);
            uint8_t byte = byte_sequence[seq_idx];
            
            // temp_sum = (pixel + byte) % 256
            int temp_sum = (static_cast<int>(original_pixel) + static_cast<int>(byte)) % 256;
            
            if (i == 0 && j == 0) {
                // First pixel: XOR with diffusion_seed
                result.at<uint8_t>(i, j) = byte ^ temp_sum ^ diffusion_seed;
            } else {
                // Other pixels: XOR with previous pixel from result frame
                int prev_i = (j > 0) ? i : i - 1;
                int prev_j = (j > 0) ? j - 1 : cols - 1;
                uint8_t prev_pixel = result.at<uint8_t>(prev_i, prev_j);
                
                result.at<uint8_t>(i, j) = byte ^ temp_sum ^ prev_pixel;
            }
            
            seq_idx++;
        }
    }
    
    image_channel = result;
}

void ImageEncryptionSystem::inverse_diffusion_operation(cv::Mat& diffused_channel, 
                                                        cv::Mat& output_channel,
                                                        const std::vector<uint8_t>& byte_sequence) {
    int rows = diffused_channel.rows;
    int cols = diffused_channel.cols;
    int pixels = rows * cols;
    
    output_channel = cv::Mat::zeros(diffused_channel.size(), CV_8U);
    
    // Process in REVERSE order (like Python!)
    int seq_idx = pixels - 1;
    for (int i = rows - 1; i >= 0; i--) {
        for (int j = cols - 1; j >= 0; j--) {
            uint8_t encrypted_pixel = diffused_channel.at<uint8_t>(i, j);
            uint8_t byte = byte_sequence[seq_idx];
            
            if (i == 0 && j == 0) {
                // First pixel (reached last in reverse): use diffusion_seed
                // original = ((encrypted ^ byte ^ seed) - byte) % 256
                int temp_sum = (static_cast<int>(encrypted_pixel) ^ static_cast<int>(byte) ^ diffusion_seed);
                int original = (temp_sum - static_cast<int>(byte) + 256) % 256;
                output_channel.at<uint8_t>(i, j) = static_cast<uint8_t>(original);
            } else {
                // Other pixels: prev_pixel is from DIFFUSED_CHANNEL (encrypted!)
                int prev_i = (j > 0) ? i : i - 1;
                int prev_j = (j > 0) ? j - 1 : cols - 1;
                uint8_t prev_pixel_encrypted = diffused_channel.at<uint8_t>(prev_i, prev_j);
                
                // original = ((encrypted ^ byte ^ prev_encrypted) - byte) % 256
                int temp_sum = (static_cast<int>(encrypted_pixel) ^ static_cast<int>(byte) ^ static_cast<int>(prev_pixel_encrypted));
                int original = (temp_sum - static_cast<int>(byte) + 256) % 256;
                output_channel.at<uint8_t>(i, j) = static_cast<uint8_t>(original);
            }
            
            seq_idx--;
        }
    }
}

std::vector<uint8_t> ImageEncryptionSystem::generate_byte_sequence(int num_pixels) {
    auto params = generate_plcm_params(*main_plcm);
    double p1 = params.first.first;    // First value for plcm1 control param
    double x1 = params.first.second;   // First value for plcm1 init condition
    double p2 = params.second.first;   // First value for plcm2 control param
    double x2 = params.second.second;  // First value for plcm2 init condition
    
    // Create plcm1 and plcm2 with these parameters (matching Python)
    PLCM plcm1(p1, x1);
    PLCM plcm2(p2, x2);
    
    int iterations = (num_pixels + BYTES_RESERVED - 1) / BYTES_RESERVED;
    
    std::vector<uint8_t> result1, result2;
    for (int i = 0; i < iterations; i++) {
        plcm1.set_x(plcm1.single_iterate(plcm1.get_x()));
        plcm2.set_x(plcm2.single_iterate(plcm2.get_x()));
        
        std::vector<uint8_t> bytes1 = plcm1.double_to_bytes(plcm1.get_x());
        std::vector<uint8_t> bytes2 = plcm2.double_to_bytes(plcm2.get_x());
        
        result1.insert(result1.end(), bytes1.begin(), bytes1.end());
        result2.insert(result2.end(), bytes2.begin(), bytes2.end());
    }
    
    // XOR both sequences
    std::vector<uint8_t> byte_sequence(num_pixels);
    for (int i = 0; i < num_pixels; i++) {
        byte_sequence[i] = result1[i] ^ result2[i];
    }
    
    return byte_sequence;
}

// Main encryption function
cv::Mat ImageEncryptionSystem::encrypt(const cv::Mat& input_image, int user_key) {
    
    cv::Mat output_image = input_image.clone();
    std::vector<cv::Mat> channels;
    cv::split(output_image, channels);
    
    // Process each channel separately (B, G, R)
    for (int ch = 0; ch < 3; ch++) {
        cv::Mat current_frame = channels[ch].clone();
        
        // 5 rounds of confusion + diffusion
        for (int round = 0; round < CONFUSION_DIFFUSION_ROUNDS; round++) {
            if (main_plcm != nullptr) delete main_plcm;
            main_plcm = new PLCM(0.37, 0.2);
            
            int seed = (user_key + round + ch) % (CONFUSION_SEED_UPPER_BOUND - CONFUSION_SEED_LOWER_BOUND) 
                      + CONFUSION_SEED_LOWER_BOUND;
            confusion_operation(current_frame, seed);
            
            double temp_x = main_plcm->single_iterate(main_plcm->x);
            diffusion_seed = static_cast<int>(temp_x * 256) & 0xFF;
            
            std::vector<uint8_t> byte_sequence = generate_byte_sequence(current_frame.rows * current_frame.cols);
            diffusion_operation(current_frame, byte_sequence);
        }
        
        channels[ch] = current_frame;
    }
    
    // Merge channels back
    cv::merge(channels, output_image);
    
    return output_image;
}

// Main decryption function
cv::Mat ImageEncryptionSystem::decrypt(const cv::Mat& encrypted_image, int user_key) {
    
    cv::Mat output_image = encrypted_image.clone();
    std::vector<cv::Mat> channels;
    cv::split(output_image, channels);
    
    // Process each channel separately (reverse order)
    for (int ch = 0; ch < 3; ch++) {
        cv::Mat current_frame = channels[ch].clone();
        
        // 5 rounds of inverse diffusion + confusion (reverse order)
        for (int round = CONFUSION_DIFFUSION_ROUNDS - 1; round >= 0; round--) {
            if (main_plcm != nullptr) delete main_plcm;
            main_plcm = new PLCM(0.37, 0.2);
            
            double temp_x = main_plcm->single_iterate(main_plcm->x);
            diffusion_seed = static_cast<int>(temp_x * 256) & 0xFF;
            
            std::vector<uint8_t> byte_sequence = generate_byte_sequence(current_frame.rows * current_frame.cols);
            
            cv::Mat after_inverse_diff = current_frame.clone();
            inverse_diffusion_operation(current_frame, after_inverse_diff, byte_sequence);
            current_frame = after_inverse_diff;
            
            int seed = (user_key + round + ch) % (CONFUSION_SEED_UPPER_BOUND - CONFUSION_SEED_LOWER_BOUND) 
                      + CONFUSION_SEED_LOWER_BOUND;
            cv::Mat after_inverse_conf = current_frame.clone();
            inverse_confusion_operation(current_frame, after_inverse_conf, seed);
            current_frame = after_inverse_conf;
        }
        
        channels[ch] = current_frame;
    }
    
    // Merge channels back
    cv::merge(channels, output_image);
    
    return output_image;
}
ImageEncryptionSystem::~ImageEncryptionSystem() {
    if (main_plcm != nullptr) {
        delete main_plcm;
        main_plcm = nullptr;
    }
}
