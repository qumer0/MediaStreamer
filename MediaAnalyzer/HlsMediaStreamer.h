#pragma once
#include<string>
#include<iostream>

extern "C" {
	#include<libavformat/avformat.h>
}

int runHslMediaStreamer();
std::string readInput();
void printInputPrograms(AVFormatContext* inputContext);
int selectInputProgram(const AVFormatContext* inputContext);