.PHONY: all clean build run encrypt decrypt help install uninstall check-deps

# Build configuration
BUILD_DIR := build
SOURCE_DIR := src
INSTALL_DIR := /usr/local/bin

# Color output
GREEN := \033[0;32m
YELLOW := \033[1;33m
RED := \033[0;31m
NC := \033[0m # No Color

all: build

build:
	@echo "$(GREEN)Creating build directory...$(NC)"
	@mkdir -p $(BUILD_DIR)
	@cd $(BUILD_DIR) && cmake .. && make
	@echo "$(GREEN)Build complete!$(NC)"
	@echo "$(GREEN)  Main tool: $(BUILD_DIR)/plcm_tool$(NC)"
	@echo "$(GREEN)  Shortcuts: plcm_encrypt, plcm_decrypt$(NC)"
	@echo ""
	@echo "Usage: ./$(BUILD_DIR)/plcm_tool [encrypt|decrypt] <image> [key] [output]"

clean:
	@echo "$(YELLOW)Cleaning build directory...$(NC)"
	@rm -rf $(BUILD_DIR)
	@echo "$(GREEN)Clean complete!$(NC)"

rebuild: clean build
	@echo "$(GREEN)Rebuild complete!$(NC)"

check-deps:
	@echo "$(YELLOW)Checking dependencies...$(NC)"
	@command -v cmake >/dev/null 2>&1 && echo "$(GREEN)✓ CMake$(NC)" || echo "$(RED)✗ CMake not found$(NC)"
	@command -v g++ >/dev/null 2>&1 && echo "$(GREEN)✓ G++$(NC)" || echo "$(RED)✗ G++ not found$(NC)"
	@pkg-config --exists opencv4 2>/dev/null && echo "$(GREEN)✓ OpenCV$(NC)" || echo "$(RED)✗ OpenCV not found$(NC)"

install-deps:
	@echo "$(YELLOW)Installing dependencies...$(NC)"
	@sudo apt-get update
	@sudo apt-get install -y build-essential cmake libopencv-dev
	@echo "$(GREEN)Dependencies installed!$(NC)"

setup: check-deps build
	@echo "$(GREEN)Setup complete!$(NC)"

encrypt: build
	@echo "Usage: ./$(BUILD_DIR)/plcm_tool encrypt <input_image> [key] [output_image]"
	@echo ""
	@echo "Examples:"
	@echo "  ./$(BUILD_DIR)/plcm_tool encrypt photo.jpg 12345 encrypted.jpg"
	@echo "  ./$(BUILD_DIR)/plcm_encrypt photo.jpg 12345 encrypted.jpg"

decrypt: build
	@echo "Usage: ./$(BUILD_DIR)/plcm_tool decrypt <encrypted_image> [key] [output_image]"
	@echo ""
	@echo "Examples:"
	@echo "  ./$(BUILD_DIR)/plcm_tool decrypt encrypted.jpg 12345 decrypted.jpg"
	@echo "  ./$(BUILD_DIR)/plcm_decrypt encrypted.jpg 12345 decrypted.jpg"

install: build
	@echo "$(YELLOW)Installing to $(INSTALL_DIR)...$(NC)"
	@sudo cp $(BUILD_DIR)/plcm_tool $(INSTALL_DIR)/plcm_tool
	@sudo ln -sf $(INSTALL_DIR)/plcm_tool $(INSTALL_DIR)/plcm_encrypt
	@sudo ln -sf $(INSTALL_DIR)/plcm_tool $(INSTALL_DIR)/plcm_decrypt
	@echo "$(GREEN)Installation complete!$(NC)"
	@echo "You can now run: plcm_tool encrypt photo.jpg 12345 encrypted.jpg"

uninstall:
	@echo "$(YELLOW)Removing from $(INSTALL_DIR)...$(NC)"
	@sudo rm -f $(INSTALL_DIR)/plcm_tool
	@sudo rm -f $(INSTALL_DIR)/plcm_encrypt
	@sudo rm -f $(INSTALL_DIR)/plcm_decrypt
	@echo "$(GREEN)Uninstallation complete!$(NC)"

help:
	@echo "$(GREEN)PLCM Image Encryption/Decryption Tool - Makefile$(NC)"
	@echo "$(GREEN)================================================$(NC)"
	@echo ""
	@echo "$(YELLOW)Build Targets:$(NC)"
	@echo "  make              - Build project (default)"
	@echo "  make build        - Explicit build target"
	@echo "  make clean        - Remove build directory"
	@echo "  make rebuild      - Clean and rebuild"
	@echo ""
	@echo "$(YELLOW)Dependency Management:$(NC)"
	@echo "  make check-deps   - Check if dependencies are installed"
	@echo "  make install-deps - Install required dependencies"
	@echo "  make setup        - Check deps and build"
	@echo ""
	@echo "$(YELLOW)Usage Information:$(NC)"
	@echo "  make encrypt      - Show encryption usage"
	@echo "  make decrypt      - Show decryption usage"
	@echo "  make help         - Show this help message"
	@echo ""
	@echo "$(YELLOW)Installation:$(NC)"
	@echo "  make install      - Install tool system-wide"
	@echo "  make uninstall    - Remove system-wide installation"
	@echo ""
	@echo "$(YELLOW)Examples:$(NC)"
	@echo "  make                     # Build"
	@echo "  make check-deps          # Verify dependencies"
	@echo "  make setup               # Check deps and build"
	@echo "  ./build/plcm_tool encrypt photo.jpg 12345 encrypted.jpg"
	@echo "  ./build/plcm_tool decrypt encrypted.jpg 12345 decrypted.jpg"
	@echo ""
	@echo "$(YELLOW)Quick Start:$(NC)"
	@echo "  1. make setup                  # Setup & build"
	@echo "  2. ./build/plcm_tool           # Show help"
	@echo "  3. ./build/plcm_tool encrypt photo.jpg 12345 encrypted.jpg"
	@echo ""


