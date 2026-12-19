#pragma once

extern "C" {
#include<libavformat/avformat.h>
#include<libavutil/avutil.h>
}


int runMediaStreamer();

void cleanRecources(AVFormatContext*& inputContext, AVFormatContext*& outputContext);