#ifndef ENCRYPTION_H
#define ENCRYPTION_H

#include "plcm.h"
#include <vector>
#include <opencv2/opencv.hpp>

// Constants
const int NUMBER_OF_PROCESSES = 3;
const int CONFUSION_DIFFUSION_ROUNDS = 5;
const int CONFUSION_SEED_UPPER_BOUND = 10000;
const int CONFUSION_SEED_LOWER_BOUND = 3000;
const int CAT_MAP_P = 3;
const int CAT_MAP_Q = 11;

/**
 * @class ImageEncryptionSystem
 * @brief Encrypts and decrypts images using PLCM algorithm
 * 
 * Implements 5 rounds of confusion (Cat Map) + diffusion (PLCM XOR)
 * for both encryption and decryption of BGR color images.
 */
class ImageEncryptionSystem {
    private:
        double control_param_1;
        double control_param_2;
        double init_condition_1;
        double init_condition_2;
        
    public:
        PLCM* main_plcm;  
        int diffusion_seed;
        
        std::pair<std::pair<double, double>, std::pair<double, double>> 
        generate_plcm_params(PLCM& main_plcm);
        
        std::vector<uint8_t> generate_byte_sequence(int num_pixels);
        
        // Public operations
        void confusion_operation(cv::Mat& image_channel, int seed);
        
        void inverse_confusion_operation(cv::Mat& confused_channel, cv::Mat& output_channel, int seed);
        
        void diffusion_operation(cv::Mat& image_channel, const std::vector<uint8_t>& byte_sequence);
        
        void inverse_diffusion_operation(cv::Mat& diffused_channel, cv::Mat& output_channel,
                                        const std::vector<uint8_t>& byte_sequence);
        
        // Constructor
        ImageEncryptionSystem(double cp1, double cp2, double ic1, double ic2);
        
        // Destructor
        ~ImageEncryptionSystem();
        
        // Public methods
        /**
         * @brief Encrypt a BGR image
         * @param input_image Input BGR image (3 channels, 8-bit)
         * @param user_key Encryption key (seed for algorithm)
         * @return Encrypted image (same size as input)
         * @throws std::runtime_error if input is not 3-channel image
         */
        cv::Mat encrypt(const cv::Mat& input_image, int user_key);
        
        /**
         * @brief Decrypt a BGR image
         * @param encrypted_image Encrypted BGR image (3 channels, 8-bit)
         * @param user_key Encryption key (must match encryption key)
         * @return Decrypted image (same size as input)
         * @throws std::runtime_error if input is not 3-channel image
         */
        cv::Mat decrypt(const cv::Mat& encrypted_image, int user_key);
};

#endif  // ENCRYPTION_H
