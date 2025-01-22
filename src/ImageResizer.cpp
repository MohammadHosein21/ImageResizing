#include "ImageResizer.h"
#include <png.h>
#include <vector>
#include <stdexcept>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <iostream>

void ImageResizer::resizeImage(const std::string& inputFile, const std::string& outputPath, int newWidth, int newHeight) {
    initializeOpenCL();

    // Read input PNG file
    FILE* input = fopen(inputFile.c_str(), "rb");
    if (!input) {
        throw std::runtime_error("Failed to open input file");
    }

    png_structp pngPtr = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!pngPtr) {
        fclose(input);
        throw std::runtime_error("Failed to create PNG read struct");
    }

    png_infop infoPtr = png_create_info_struct(pngPtr);
    if (!infoPtr) {
        png_destroy_read_struct(&pngPtr, nullptr, nullptr);
        fclose(input);
        throw std::runtime_error("Failed to create PNG info struct");
    }

    if (setjmp(png_jmpbuf(pngPtr))) {
        png_destroy_read_struct(&pngPtr, &infoPtr, nullptr);
        fclose(input);
        throw std::runtime_error("Error during PNG reading");
    }

    png_init_io(pngPtr, input);
    png_read_info(pngPtr, infoPtr);

    int width = png_get_image_width(pngPtr, infoPtr);
    int height = png_get_image_height(pngPtr, infoPtr);

    // Print input image dimensions
    std::cout << "Input image dimensions: " << width << "x" << height << std::endl;

    png_bytep* rowPointers = new png_bytep[height];

    for (int y = 0; y < height; y++) {
        rowPointers[y] = new png_byte[width * 4];
    }

    png_read_image(pngPtr, rowPointers);
    fclose(input);


    std::vector<unsigned char> inputImageData(width * height * 4);
    for (int y = 0; y < height; y++) {
        memcpy(&inputImageData[y * width * 4], rowPointers[y], width * 4);
    }

    std::vector<unsigned char> outputImageData(newWidth * newHeight * 4);

    // OpenCL kernel for resizing
    const char* kernelSource = R"(
    __kernel void resizeImage(
        __global const uchar* inputImage,
        __global uchar* outputImage,
        int inputWidth, int inputHeight,
        int outputWidth, int outputHeight
    ) {
        int x = get_global_id(0);
        int y = get_global_id(1);

        if (x < outputWidth && y < outputHeight) {
            float scaleX = (float)inputWidth / outputWidth;
            float scaleY = (float)inputHeight / outputHeight;

            int srcX = (int)(x * scaleX);
            int srcY = (int)(y * scaleY);

            int srcIndex = (srcY * inputWidth + srcX) * 4;
            int dstIndex = (y * outputWidth + x) * 4;

            outputImage[dstIndex] = inputImage[srcIndex];
            outputImage[dstIndex + 1] = inputImage[srcIndex + 1];
            outputImage[dstIndex + 2] = inputImage[srcIndex + 2];
            outputImage[dstIndex + 3] = inputImage[srcIndex + 3];
        }
    }
    )";

    cl_int err;
    cl_program program = clCreateProgramWithSource(context, 1, &kernelSource, nullptr, &err);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to create OpenCL program");
    }

    err = clBuildProgram(program, 1, &deviceId, nullptr, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to build OpenCL program");
    }

    cl_kernel kernel = clCreateKernel(program, "resizeImage", &err);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to create OpenCL kernel");
    }

    cl_mem inputBuffer = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, inputImageData.size(), inputImageData.data(), &err);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to create OpenCL input buffer");
    }

    cl_mem outputBuffer = clCreateBuffer(context, CL_MEM_WRITE_ONLY, outputImageData.size(), nullptr, &err);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to create OpenCL output buffer");
    }

    err = clSetKernelArg(kernel, 0, sizeof(cl_mem), &inputBuffer);
    err |= clSetKernelArg(kernel, 1, sizeof(cl_mem), &outputBuffer);
    err |= clSetKernelArg(kernel, 2, sizeof(int), &width);
    err |= clSetKernelArg(kernel, 3, sizeof(int), &height);
    err |= clSetKernelArg(kernel, 4, sizeof(int), &newWidth);
    err |= clSetKernelArg(kernel, 5, sizeof(int), &newHeight);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to set OpenCL kernel arguments");
    }

    size_t globalWorkSize[2] = { static_cast<size_t>(newWidth), static_cast<size_t>(newHeight) };
    err = clEnqueueNDRangeKernel(commandQueue, kernel, 2, nullptr, globalWorkSize, nullptr, 0, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to enqueue OpenCL kernel");
    }

    err = clEnqueueReadBuffer(commandQueue, outputBuffer, CL_TRUE, 0, outputImageData.size(), outputImageData.data(), 0, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to read OpenCL output buffer");
    }

    clReleaseMemObject(inputBuffer);
    clReleaseMemObject(outputBuffer);
    clReleaseKernel(kernel);
    clReleaseProgram(program);

    // Write the output PNG file
    auto t = std::time(nullptr);
    auto tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << outputPath << "/resized_" << std::put_time(&tm, "%Y%m%d_%H%M%S") << ".png";
    std::string outputFile = oss.str();

    FILE* output = fopen(outputFile.c_str(), "wb");
    if (!output) {
        throw std::runtime_error("Failed to open output file");
    }

    png_structp pngWritePtr = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!pngWritePtr) {
        fclose(output);
        throw std::runtime_error("Failed to create PNG write struct");
    }

    png_infop infoWritePtr = png_create_info_struct(pngWritePtr);
    if (!infoWritePtr) {
        png_destroy_write_struct(&pngWritePtr, nullptr);
        fclose(output);
        throw std::runtime_error("Failed to create PNG info struct");
    }

    if (setjmp(png_jmpbuf(pngWritePtr))) {
        png_destroy_write_struct(&pngWritePtr, &infoWritePtr);
        fclose(output);
        throw std::runtime_error("Error during PNG writing");
    }

    png_init_io(pngWritePtr, output);
    png_set_IHDR(pngWritePtr, infoWritePtr, newWidth, newHeight,
                 8, PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);

    png_bytep* resizedRowPointers = new png_bytep[newHeight];
    for (int y = 0; y < newHeight; y++) {
        resizedRowPointers[y] = &outputImageData[y * newWidth * 4];
    }

    png_set_rows(pngWritePtr, infoWritePtr, resizedRowPointers);
    png_write_png(pngWritePtr, infoWritePtr, PNG_TRANSFORM_IDENTITY, nullptr);

    fclose(output);
    std::cout << "Resized image saved as: " << outputFile << std::endl;


    for (int y = 0; y < height; y++) {
        delete[] rowPointers[y];
    }
    delete[] rowPointers;

    delete[] resizedRowPointers;
}

void ImageResizer::initializeOpenCL() {
    cl_int err;

    cl_platform_id platform;
    err = clGetPlatformIDs(1, &platform, nullptr);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to find OpenCL platform");
    }

    err = clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &deviceId, nullptr);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to find OpenCL device");
    }

    context = clCreateContext(nullptr, 1, &deviceId, nullptr, nullptr, &err);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to create OpenCL context");
    }

    commandQueue = clCreateCommandQueue(context, deviceId, 0, &err);
    if (err != CL_SUCCESS) {
        throw std::runtime_error("Failed to create OpenCL command queue");
    }
}
