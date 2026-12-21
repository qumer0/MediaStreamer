#pragma once
extern "C" {
#include<libavformat/avformat.h>
}
#include<vector>

int runModularMediaStreamer();
int openInput(const char* url, AVFormatContext*& inputContext);
void closeInput(AVFormatContext*& inputContext);
int createOutput(const char* url, const char* formatName, AVFormatContext*& outputContext);
void closeOutput(AVFormatContext*& outputContext);
int createOutputStreams(AVFormatContext* inputContext, AVFormatContext* outputContext, std::vector<int>& streamMapping);
int openOutputIO(const char* url, AVFormatContext* outputContext);
int processPacket(AVFormatContext* inputContext, AVFormatContext* outputContext, const std::vector<int>& streamMapping);


