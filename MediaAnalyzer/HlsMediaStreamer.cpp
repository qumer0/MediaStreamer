#include "HlsMediaStreamer.h"
#include "ModularMediaStreamer.h"
#include<iostream>
#include<string>

extern "C" {
	#include<libavformat/avformat.h>
	#include<libavutil/avutil.h>
	#include <libavutil/mem.h>
	
}


void printInputPrograms(AVFormatContext* inputContext) {
	std::cout << "Total Progmram Count : " << inputContext->nb_programs << "\n";
	std::cout << "Total Streams Count : " << inputContext->nb_streams << "\n";

	char* buff = nullptr;
	char key_val_sep = '=';
	char pairs_sep = ',';


	for (unsigned int i = 0; i < inputContext->nb_programs; i++) {
		std::cout << "-------------------------------- Program " << i << " --------------------------------------------- \n";
		std::cout << "Program id : " << inputContext->programs[i]->id << "\n";
		AVDictionary* dict = inputContext->programs[i]->metadata;
		int isGetDictString = av_dict_get_string(dict, &buff, key_val_sep, pairs_sep);
		if (isGetDictString < 0) {
			std::cout << "Error Dict 2 String :" << isGetDictString << "\n";
		}
		else {
			std::cout << "Program Metadata : " << buff << "\n\n";
		}




		std::cout << "Program Stream count : " << inputContext->programs[i]->nb_stream_indexes << "\n\n";
		for (unsigned int k = 0; k < inputContext->programs[i]->nb_stream_indexes; k++) {
			unsigned int streamIndex = inputContext->programs[i]->stream_index[k];
			

			AVMediaType mediatype = inputContext->streams[streamIndex]->codecpar->codec_type;
			AVCodecID codecID = inputContext->streams[streamIndex]->codecpar->codec_id;
			int width = 0;
			int height = 0;
			std::string resolution{};
			int sampleRate = 0;

			if (mediatype == AVMEDIA_TYPE_VIDEO) {


				if (inputContext->streams[streamIndex]->codecpar->width > 0  && inputContext->streams[streamIndex]->codecpar->height > 0) {
					width = inputContext->streams[streamIndex]->codecpar->width;
					height = inputContext->streams[streamIndex]->codecpar->height;

					resolution = std::to_string(width) + "/" + std::to_string(height);
					

				}
				else {
					resolution = "Unknown";
				}


			}
			else if (mediatype == AVMEDIA_TYPE_AUDIO) {

				if (inputContext->streams[streamIndex]->codecpar->sample_rate > 0) {
					sampleRate = inputContext->streams[streamIndex]->codecpar->sample_rate;
				}
				else {
					sampleRate = 0;
				}
				 
			}


			
			
			std::cout << "Stream Index : " << streamIndex << "\n";
			std::cout << "Media Type : " << ((av_get_media_type_string(mediatype)==NULL) ? "Unknown": av_get_media_type_string(mediatype)) << "\n";
			std::cout << "Codec :" << avcodec_get_name(codecID) << "\n";
			if (mediatype == AVMEDIA_TYPE_VIDEO) {
				std::cout << "Resolution :" << resolution << "\n\n";
			}
			if (mediatype == AVMEDIA_TYPE_AUDIO) {
				std::cout << "Sample Rate : " << ((sampleRate != 0) ?  std::to_string(sampleRate) : "Unkown") << "\n\n";
			}



		}
		




		
		av_freep(&buff);
	}

}

int selectInputProgram(const AVFormatContext* inputContext) {
	
	std::cout << "Select Program Index : \n" ;

	int programIndex =-1;

	if (!(std::cin >> programIndex)) {
		std::cout << "Invalid Input \n";
		return -1;
	}




	if (programIndex < 0 || static_cast<unsigned int>(programIndex) >= inputContext->nb_programs ) {
		std::cout << "Selected index out of range  \n";
		return -1;
	}

	return programIndex;
}


std::string readInput() {
	std::string url;

	std::cout << "Enter Input Url  : \n";
	std::getline(std::cin, url);
	return url;
}


int runHslMediaStreamer() {
	std::cout << "HSL Media Streamer Started \n";
	std::string urlString = readInput();
	const char* url = urlString.c_str();

	AVFormatContext* inputContext = nullptr;

	int isInputOpen = openInput(url, inputContext);
	if (isInputOpen < 0) {
		std::cout << "Input Open : Failed \n";
		std::cout << "Error Code : " << isInputOpen << "\n";
		return 1;
	}
	std::cout << "Input Open : Success \n";

	std::cout << "Input Format :" << inputContext->iformat->name << "\n";
	printInputPrograms(inputContext);

	int selectedProgram = selectInputProgram(inputContext);

	if (selectedProgram < 0) {
		closeInput(inputContext);
		return 1;
	}

	std::cout << "Selected Program : " << selectedProgram << "\n";


	closeInput(inputContext);


	return 0;
}



