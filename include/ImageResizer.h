//
// Created by alpha on 1/22/2025.
//

#ifndef IMAGERESIZE_IMAGERESIZER_H
#define IMAGERESIZE_IMAGERESIZER_H


#include <string>
#include <CL/opencl.h>

class ImageResizer {
public:
    void resizeImage(const std::string& inputFile, const std::string& outputFile, int newWidth, int newHeight);

private:
    void initializeOpenCL();
    cl_context context;
    cl_command_queue commandQueue;
    cl_program program;
    cl_device_id deviceId;
};


#endif //IMAGERESIZE_IMAGERESIZER_H
