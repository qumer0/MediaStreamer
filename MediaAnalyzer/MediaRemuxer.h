
extern "C" {
#include<libavformat/avformat.h>
#include<libavutil/avutil.h>
}


#pragma once
int runMediaRemuxer();
void close_input_and_free_output(AVFormatContext*& inputContext, AVFormatContext*& outputContext);