#include "encryption.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            std::cout << "PLCM Image Encryption/Decryption Tool" << std::endl;
            std::cout << "=====================================" << std::endl;
            std::cout << std::endl;
            std::cout << "Usage 1 (Encrypt): " << argv[0] << " encrypt <input_image> [key] [output_image]" << std::endl;
            std::cout << "Usage 2 (Decrypt): " << argv[0] << " decrypt <encrypted_image> [key] [output_image]" << std::endl;
            std::cout << std::endl;
            std::cout << "Examples:" << std::endl;
            std::cout << "  " << argv[0] << " encrypt photo.jpg 12345 encrypted.jpg" << std::endl;
            std::cout << "  " << argv[0] << " decrypt encrypted.jpg 12345 decrypted.jpg" << std::endl;
            std::cout << std::endl;
            std::cout << "Parameters:" << std::endl;
            std::cout << "  input_image/encrypted_image: Path to image file" << std::endl;
            std::cout << "  key: Encryption key (default: 12345)" << std::endl;
            std::cout << "  output_image: Path to save output (default: encrypted.jpg or decrypted.jpg)" << std::endl;
            return 1;
        }
        
        std::string mode = argv[1];
        if (mode != "encrypt" && mode != "decrypt") {
            std::cerr << "Error: Mode must be 'encrypt' or 'decrypt'" << std::endl;
            return 1;
        }
        
        if (argc < 3) {
            std::cerr << "Error: Missing input image path" << std::endl;
            return 1;
        }
        
        std::string input_path = argv[2];
        int user_key = (argc > 3) ? std::stoi(argv[3]) : 12345;
        std::string output_path;
        
        if (argc > 4) {
            output_path = argv[4];
        } else {
            output_path = (mode == "encrypt") ? "encrypted.jpg" : "decrypted.jpg";
        }
        
        // Read image
        std::cout << "Loading image: " << input_path << std::endl;
        cv::Mat image = cv::imread(input_path);
        
        if (image.empty()) {
            std::cerr << "Error: Cannot load image from " << input_path << std::endl;
            return 1;
        }
        
        std::cout << "Image size: " << image.rows << "x" << image.cols << " (" << image.channels() << " channels)" << std::endl;
        std::cout << "Using key: " << user_key << std::endl;
        
        // Create encryption system
        // Parameters: cp1=0.37, cp2=0.25, ic1=0.2, ic2=0.1
        ImageEncryptionSystem encryptor(0.37, 0.25, 0.2, 0.1);
        
        cv::Mat result;
        if (mode == "encrypt") {
            std::cout << "Encrypting image..." << std::endl;
            result = encryptor.encrypt(image, user_key);
        } else {
            std::cout << "Decrypting image..." << std::endl;
            result = encryptor.decrypt(image, user_key);
        }
        
        // Save result
        std::cout << "Saving output to: " << output_path << std::endl;
        cv::imwrite(output_path, result);
        
        std::cout << "Done! Output saved to: " << output_path << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
