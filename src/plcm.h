#ifndef PLCM_H
#define PLCM_H

#include <vector>
#include <cmath>
#include <iostream>
#include <cstring>
#include <cstdint>

const int PRE_ITERATIONS = 1000;
const int BYTES_RESERVED = 6;

class PLCM {
    private:
        double p;
        
    public:
        double x;  // Made public for state access
        
        void _pre_iterate() {
            for (int i = 0; i < PRE_ITERATIONS; i++) {
                x = single_iterate(x);
            }
        }
        
    public:
        // Constructor
        PLCM(double control_param, double init_condition) {
            if (control_param >= 0.5) {
                control_param = 1.0 - control_param;
            }
            p = control_param;
            x = init_condition;
            _pre_iterate();
        }
        
        // Single iterate function (with recursion support like Python)
        double single_iterate(double x_val) {
            if (0 <= x_val && x_val < p) {
                return x_val / p;
            } else if (p <= x_val && x_val <= 0.5) {
                return (x_val - p) / (0.5 - p);
            } else {
                // Recursive case: x_val > 0.5
                return single_iterate(1.0 - x_val);
            }
        }
        
        // Convert double to bytes
        std::vector<uint8_t> double_to_bytes(double value) {
            std::vector<uint8_t> bytes(BYTES_RESERVED);
            memcpy(bytes.data(), (uint8_t*)&value + 2, BYTES_RESERVED);
            return bytes;
        }
        
        // Iterate and get bytes
        std::pair<double, std::vector<uint8_t>> iterate_and_get_bytes(int iterations) {
            std::vector<uint8_t> byte_list;
            
            for (int i = 0; i < iterations; i++) {
                x = single_iterate(x);
                std::vector<uint8_t> bytes = double_to_bytes(x);
                byte_list.insert(byte_list.end(), bytes.begin(), bytes.end());
            }
            
            return std::make_pair(x, byte_list);
        }
        
        // Getter for x
        double get_x() const {
            return x;
        }
        
        // Setter for x
        void set_x(double value) {
            x = value;
        }
        
        // Getter for p
        double get_p() const {
            return p;
        }
        
        // Setter for p
        void set_p(double value) {
            p = value;
        }
};

// Generate byte sequence from 2 PLCM instances (XOR)
static std::vector<uint8_t> generate_byte_sequence_from_plcm(PLCM& plcm1, PLCM& plcm2, int size) {
    std::vector<uint8_t> byte_sequence;
    
    for (int i = 0; i < size; i++) {
        double x1 = plcm1.single_iterate(plcm1.get_x());
        plcm1.set_x(x1);
        
        double x2 = plcm2.single_iterate(plcm2.get_x());
        plcm2.set_x(x2);
        
        std::vector<uint8_t> bytes1 = plcm1.double_to_bytes(x1);
        std::vector<uint8_t> bytes2 = plcm2.double_to_bytes(x2);
        
        if (!bytes1.empty() && !bytes2.empty()) {
            uint8_t xored = bytes1[0] ^ bytes2[0];
            byte_sequence.push_back(xored);
        }
    }
    
    return byte_sequence;
}

#endif  // PLCM_H
