#include <iostream>
#include "ImageResizer.h"

int main() {
    std::cout << "Enter the input file path: ";
    std::string inputFile;
    std::cin >> inputFile;

    std::cout << "Enter the output file path: ";
    std::string outputFile;
    std::cin >> outputFile;

    std::cout << "Enter the new width: ";
    int newWidth;
    std::cin >> newWidth;

    std::cout << "Enter the new height: ";
    int newHeight;
    std::cin >> newHeight;

    try {
        ImageResizer resizer;
        resizer.resizeImage(inputFile, outputFile, newWidth, newHeight);
        std::cout << "Image resized successfully!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}