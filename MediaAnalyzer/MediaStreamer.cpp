#include "MediaStreamer.h"
#include<iostream>
#include<vector>

extern "C" {
	#include<libavformat/avformat.h>
	#include<libavutil/avutil.h>
	

}



int runMediaStreamer() {

	const char* version = av_version_info();
	const char* url = "C:\\Users\\omerdogan\\source\\repos\\MediaAnalyzer\\video.mp4";
	const char* outputUrl = "paced_output.ts";
	





	std::cout << "Media Streamer Started \n";

	std::cout << "FFmpeg Version : " << version << "\n";

	AVFormatContext* inputContext = nullptr;

	int isContextOpen = avformat_open_input(&inputContext, url, nullptr, nullptr);
	if (isContextOpen != 0) {

		std::cout << "Input Open : Failed \n";
		return 1;
	}






	std::cout << "Input Open : Success \n";

	int isStreamOpen = avformat_find_stream_info(inputContext, nullptr);

	if (isStreamOpen < 0) {
		std::cout << "Stream Info : Failed \n";
		avformat_close_input(&inputContext);
		return 1;
	}



	std::cout << "Stream Info : Success \n";

	std::cout << "Total Streams : " << inputContext->nb_streams << "\n";


	AVFormatContext* outputContext = nullptr;


	int isOutContextOpen = avformat_alloc_output_context2(&outputContext, nullptr, "mpegts", outputUrl);

	if (isOutContextOpen < 0) {
		std::cout << "Output alloc : failed \n";
		cleanRecources(inputContext, outputContext);
		return 1;
	}

	std::cout << "Output alloc : success \n";

	std::cout << "Output context name : " << outputContext->oformat->name<< "\n";
	std::cout << "Output Streams count : " << outputContext->nb_streams << "\n";


	std::vector<int> streamMapping(inputContext->nb_streams, -1);



	for (unsigned i = 0; i < inputContext->nb_streams; i++) {

		AVMediaType mediatype = inputContext->streams[i]->codecpar->codec_type;
		if(!(mediatype == AVMEDIA_TYPE_AUDIO or mediatype == AVMEDIA_TYPE_VIDEO)) {
			
			continue;
		}



		AVStream* outStream = avformat_new_stream(outputContext, nullptr);

		if (outStream == nullptr) {
			std::cout << "Output Stream Creation failed \n";
			cleanRecources(inputContext, outputContext);
			return 1;
		}

		std::cout << "Output Stream Creation Success \n";

		int isCopyOk = avcodec_parameters_copy(outStream->codecpar, inputContext->streams[i]->codecpar);
		if (isCopyOk < 0) {
			std::cout << "Codec Copy Failed \n";
			cleanRecources(inputContext, outputContext);
			return 1;
		}


		std::cout << "Codec Copy Success \n";
		outStream->codecpar->codec_tag = 0;
		streamMapping[i] = outStream->index;
	}



	std::cout << "--------------------------------------------------------------- \n";
	for (size_t i = 0; i < streamMapping.size(); i++) {
		std::cout << "Input stream index : " << i << "->  Output stream index : " << streamMapping[i] << "\n";
	}


	if (outputContext->nb_streams <= 0) {
		std::cout << "Output stream not exist io was not created \n";
		cleanRecources(inputContext, outputContext);
		return 1;
	}


	if (outputContext->oformat->flags & AVFMT_NOFILE) {
		std::cout << "IO Open Muxer \n";

	}
	else
	{
		
		int isioOpen = avio_open(&outputContext->pb, outputUrl, AVIO_FLAG_WRITE);
		
		if (isioOpen < 0) {
			std::cout << "IO Open Failed \n";
			cleanRecources(inputContext, outputContext);
			return 1;
		}
		std::cout << "IO Open Success \n";





	}


	int isWriteHeader = avformat_write_header(outputContext, nullptr);
	if (isWriteHeader < 0) {
		std::cout << "Can not write header \n";
		cleanRecources(inputContext, outputContext);
		return 1;
	}

	std::cout << " Header Write \n";
	for (unsigned int i = 0; i < outputContext->nb_streams; i++) {
		std::cout << i << ". Stream Time base : " << outputContext->streams[i]->time_base.num << " / " << outputContext->streams[i]->time_base.den << "\n";
	}



	AVPacket* packet = av_packet_alloc();

	if (packet == nullptr) {
		std::cout << "Packet Allocation failed \n";
		cleanRecources(inputContext, outputContext);
		return 1;
	}

	unsigned int readedPacketCount = 0;
	unsigned int videoPacketCount = 0;
	unsigned int audioPacketCount = 0;

	std::cout << "-------------------------Packet Read----------------------------\n";
	while (true) {
		
		int isreadFrame = av_read_frame(inputContext, packet);

		if (isreadFrame == AVERROR_EOF) {
			std::cout << "End Of File \n";

			break;
		}
		else if (isreadFrame == AVERROR(EAGAIN)) {
			std::cout << "Packet can not read temporary \n";
			continue;
		}

		else if (isreadFrame == 0) {
			readedPacketCount++;
			int inputIndex = packet->stream_index;
			if (inputIndex < 0 || static_cast<size_t>(inputIndex) >= streamMapping.size()) {
				std::cout << "InputIndex out of bounds in StreamMapping \n";
				av_packet_unref(packet);
				
				continue;
			}
			int outIndex = streamMapping[inputIndex];

			if (outIndex == -1) {
				av_packet_unref(packet);
				
				continue;
			}

			AVStream* inputStream = inputContext->streams[inputIndex];
			AVStream* outputStream = outputContext->streams[outIndex];

			av_packet_rescale_ts(packet, inputStream->time_base, outputStream->time_base);

			packet->stream_index = outIndex;
			packet->pos = -1;

			AVMediaType packetStreamMediaType = inputStream->codecpar->codec_type;

			int isWriteFrame = av_interleaved_write_frame(outputContext, packet);
			if (isWriteFrame != 0) {
				std::cout << " Write Frame Failed \n";
				av_packet_free(&packet);
				cleanRecources(inputContext, outputContext);
				return 1;
			}
			if (packetStreamMediaType == AVMEDIA_TYPE_AUDIO) {
				audioPacketCount++;
			}
			if (packetStreamMediaType == AVMEDIA_TYPE_VIDEO) {
				videoPacketCount++;
			}

			

		}


		else {
			std::cout << " Frame Read Error \n";
			av_packet_free(&packet);
			av_write_trailer(outputContext);
			cleanRecources(inputContext, outputContext);
			return 1;
		}


	}


	av_packet_free(&packet);


	int istrailer = av_write_trailer(outputContext);
	if (istrailer < 0) {
		std::cout << "Trailer not writed \n";
		cleanRecources(inputContext, outputContext);
		return 1;
	}
	std::cout << "Trailer writed \n";


	std::cout << "--------------------------------------------------------------------\n";
	std::cout << "Packet Readed : " << readedPacketCount << "\n";
	std::cout << "Succecfully readed video packets : " << videoPacketCount << "\n";
	std::cout << "Succecfully readed audio packets : " << audioPacketCount << "\n";


	cleanRecources(inputContext, outputContext);
	//avformat_free_context(outputContext);
	//avformat_close_input(&inputContext);
	return 0;
}


void cleanRecources(AVFormatContext*& inputContext, AVFormatContext*& outputContext) {

	if (inputContext != nullptr) {
		avformat_close_input(&inputContext);
	}

	if (outputContext != nullptr) {

		if (outputContext->pb != nullptr && !(outputContext->oformat->flags & AVFMT_NOFILE)) {

			avio_closep(&outputContext->pb);

		}

		avformat_free_context(outputContext);
		outputContext = nullptr;
	}
}