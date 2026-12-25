#include "ModularMediaStreamer.h"
#include "HlsMediaStreamer.h"
#include<iostream>
#include<climits>


extern "C" {
#include<libavformat/avformat.h>
#include<libavutil/time.h>
}


int runModularMediaStreamer() {
	std::string urlStr = readInput();
	const char* url = urlStr.c_str();
	AVFormatContext* inputContext = nullptr;
	// const char* outputURL = "modular_output.ts";
	const char* outputURL = "udp://10.21.10.191:5000?pkt_size=1316";   // standart 1500Mtu da udp ipv4 balýðý 20 byte udp baþlýðý 8 byte 1472 byte kalýyor geriye, muzer paket boyutlarý 188byte , kalan 1472 byte içerisine 7 adet muxer 188 byte sýðýyor, 8. 1504 byte yapýyor ve son muxer paketi yarým gidiyor bu da senkron sýkýntýlarý ve çözümleme hatalarýna sebep oluyor. Oyüzden boyut belirtmek zorundayýz.
	const char* formatname = "mpegts";
	AVFormatContext* outputContext = nullptr;
	std::vector<int> streamMapping;
	int64_t startTýme = 0;
	int64_t endTýme = 0;

	int isInputOpen = openInput(url, inputContext);


	if (isInputOpen < 0) {
		std::cout << "Input Open Failed Ffmpeg error code : " << isInputOpen << "\n";
		return 1;
	}


	int isOutputCreated = createOutput(outputURL, formatname, outputContext);
	if (isOutputCreated < 0) {
		std::cout << "Output Cannot Created Ffmpeg error code : " << isOutputCreated << "\n";
		closeInput(inputContext);
		return 1;
	}

	std::cout << "Input Format :  " << inputContext->iformat->name << "\n";
	std::cout << "Output Format : " << outputContext->oformat->name << "\n";


	int isOutputStreamCreated = createOutputStreams(inputContext, outputContext, streamMapping);

	if (isOutputStreamCreated < 0) {
		std::cout << "Output Stream Create Failed  " << "\n";
		closeInput(inputContext);
		closeOutput(outputContext);
		return 1;
	}


	std::cout << "\n";

	std::cout << "Output Total Streams : " << outputContext->nb_streams << "\n";

	std::cout << "\n";


	for (size_t i = 0; i < streamMapping.size(); i++) {
		std::cout << "Input Stream : " << i << " -> " << "Output Stream " << streamMapping[i] << "\n";
	}



	int isIOOPen = openOutputIO(outputURL, outputContext);

	if (isIOOPen < 0) {
		std::cout << "IO Open Failed Ffmpeg error code : " << isIOOPen << "\n";
		closeOutput(outputContext);
		closeInput(inputContext);
		return 1;
	}


	std::cout << "Output IO Open : Success \n";

	for (size_t i = 0; i < outputContext->nb_streams; i++) {
		std::cout << i << ".  Output Stream Time Base : " << outputContext->streams[i]->time_base.num << "/" << outputContext->streams[i]->time_base.den << "\n";
	}


	int isHeaderWrite = avformat_write_header(outputContext, nullptr);

	if (isHeaderWrite < 0) {
		std::cout << "Header not writed Ffmpeg error code : " << isHeaderWrite << "\n";
		closeInput(inputContext);
		closeOutput(outputContext);
		return 1;
	}

	std::cout << "Header Writed Success \n";



	for (size_t i = 0; i < outputContext->nb_streams; i++) {
		std::cout << i << ".  Output Stream Time Base : " << outputContext->streams[i]->time_base.num << "/" << outputContext->streams[i]->time_base.den << "\n";
	}



	std::cout << "\n Packet Process Begin \n";

	startTýme = av_gettime_relative();

	int isProcessPacket = processPacket(inputContext, outputContext, streamMapping);

	endTýme = av_gettime_relative();

	if (isProcessPacket < 0) {
		std::cout << "Error While Processing Packets FFmpeg Error Code : " << isProcessPacket << "\n";
		closeInput(inputContext);
		closeOutput(outputContext);
		return 1;
	}

	std::cout << "Packet Process Success \n";

	int isTrailerWrite = av_write_trailer(outputContext);
	if (isTrailerWrite < 0) {
		std::cout << "Trailer not writed Ffmpeg error code : " << isTrailerWrite << "\n";
		closeInput(inputContext);
		closeOutput(outputContext);
		return 1;
	}
	std::cout << "Trailer Writed Success \n";



	std::cout << "Start : " << startTýme << "\n";
	std::cout << "End : " << endTýme << "\n";
	std::cout << "Diff : " << endTýme - startTýme << "\n";



	std::cout << "Media Duration : " << static_cast<double>(inputContext->duration) / AV_TIME_BASE << "\n";
	std::cout << "Processing time : " << static_cast<double>(endTýme - startTýme) / AV_TIME_BASE << "\n";
	std::cout << "Processing Speed : " << static_cast<double>(inputContext->duration) / static_cast<double>(endTýme - startTýme) << "\n";

	closeInput(inputContext);
	closeOutput(outputContext);
	return 0;
}


int openInput(const char* url, AVFormatContext*& inputContext) {


	int isFormatOpen = avformat_open_input(&inputContext, url, nullptr, nullptr);

	if (isFormatOpen < 0) {
		std::cout << "Format open Failed \n";
		return isFormatOpen;
	}

	int isStreamInfo = avformat_find_stream_info(inputContext, nullptr);

	if (isStreamInfo < 0) {
		std::cout << "Stream open Failed \n";
		avformat_close_input(&inputContext);
		return isStreamInfo;
	}


	return 0;
}






int createOutput(const char* url, const char* formatName, AVFormatContext*& outputContext) {

	int isOutputAlloc = avformat_alloc_output_context2(&outputContext, nullptr, formatName, url);

	if (isOutputAlloc < 0) {
		return isOutputAlloc;
	}


	return 0;

}




int createOutputStreams(AVFormatContext* inputContext, AVFormatContext* outputContext, std::vector<int>& streamMapping) {

	if (inputContext->nb_streams == 0) {
		return AVERROR_STREAM_NOT_FOUND;
	}

	streamMapping.assign(inputContext->nb_streams, -1);

	for (unsigned int i = 0; i < inputContext->nb_streams; i++) {

		if (!(inputContext->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO or inputContext->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO)) {



			continue;
		}

		AVStream* oStream = avformat_new_stream(outputContext, nullptr);


		if (oStream == nullptr) {
			return AVERROR(ENOMEM);
		}

		int isCopyOk = avcodec_parameters_copy(oStream->codecpar, inputContext->streams[i]->codecpar);

		if (isCopyOk < 0) {
			return isCopyOk;
		}

		oStream->codecpar->codec_tag = 0;

		streamMapping[i] = oStream->index;
	}

	if (outputContext->nb_streams == 0) {
		return AVERROR_STREAM_NOT_FOUND;
	}

	return 0;
}







int openOutputIO(const char* url, AVFormatContext* outputContext) {



	if (outputContext->oformat->flags & AVFMT_NOFILE) {
		return 0;
	}

	int isOutIO = avio_open(&outputContext->pb, url, AVIO_FLAG_WRITE);

	if (isOutIO < 0) {
		return isOutIO;
	}




	return 0;
}







int processPacket(AVFormatContext* inputContext, AVFormatContext* outputContext, const std::vector<int>& streamMapping) {

	AVPacket* packet = av_packet_alloc();

	if (packet == nullptr) {
		std::cout << "Packet Allocation Failed \n";
		return AVERROR(ENOMEM);
	}

	unsigned int readedPacketCount = 0;
	unsigned int videoPacketCount = 0;
	unsigned int audioPacketCount = 0;
	PacingState state{};


	while (true) {
		int isFrameRead = av_read_frame(inputContext, packet);
		if (isFrameRead == AVERROR_EOF) {
			break;
		}
		else if (isFrameRead == AVERROR(EAGAIN)) {
			continue;
		}
		else if (isFrameRead < 0) {
			std::cout << "Frame Read Error Ffmpeg error code : " << isFrameRead << "\n";
			av_packet_free(&packet);
			return isFrameRead;
		}
		readedPacketCount++;
		int inputIndex = packet->stream_index;

		if (inputIndex < 0 || static_cast<size_t>(inputIndex) >= streamMapping.size()) {
			av_packet_unref(packet);
			continue;
		}

		int isStreamMapNOk = streamMapping[inputIndex];

		if (isStreamMapNOk == -1) {
			av_packet_unref(packet);
			continue;
		}






		AVStream* inputStream = inputContext->streams[inputIndex];
		AVStream* outStream = outputContext->streams[isStreamMapNOk];

		// pacing

		//if (packet->dts != AV_NOPTS_VALUE) {

		//	int64_t dtsus = av_rescale_q(packet->dts,inputStream->time_base,AV_TIME_BASE_Q);
		//	

		//	if (firstDtsFound == false) {

		//			firstDtsUs = dtsus;
		//			pacingStartus = av_gettime_relative();
		//			firstDtsFound = true;
		//	}




		//	int64_t targetTýme = dtsus - firstDtsUs;
		//	
		//	int64_t elapedUs = av_gettime_relative() - pacingStartus;
		//	int64_t  waitUs = targetTýme - elapedUs;
		//	
		//	
		//	if (waitUs > 0 && waitUs <= UINT_MAX) {
		//		int isWaitOk = av_usleep(static_cast<unsigned int>(waitUs));

		//		if (isWaitOk < 0) {
		//			av_packet_free(&packet);

		//			return isWaitOk;
		//		}
		//	}
		//	else {
		//		av_packet_free(&packet);
		//		return -1;
		//	}

		//	

		//	if (readedPacketCount <= 10) {
		//		std::cout << "-------------------------------------------------------------------- \n";
		//		std::cout << "First DTS :" << firstDtsUs << "\n";
		//		std::cout << "Original DTS :" << packet->dts  << "\n";
		//		std::cout << "Seconds DTS :" << static_cast<double>(dtsus) / AV_TIME_BASE << "\n";
		//		std::cout << "Target Time :" << targetTýme << "\n";
		//		std::cout << "Elapsed Time :" << elapedUs << "\n";
		//		std::cout << "Wait time :" << waitUs << "\n";
		//		std::cout << "--------------------------------------------------------------------\n";
		//	}
		//	
		//}

		
		int isPace = pacePacket(packet, inputStream->time_base, state);

		if (isPace < 0) {
			av_packet_free(&packet);

			return isPace;
		}


		av_packet_rescale_ts(packet, inputStream->time_base, outStream->time_base);

		packet->stream_index = isStreamMapNOk;
		packet->pos = -1;

		int isSendMuxer = av_interleaved_write_frame(outputContext, packet);

		if (isSendMuxer < 0) {
			av_packet_free(&packet);
			return isSendMuxer;
		}
		AVMediaType packetStreamMediaType = inputStream->codecpar->codec_type;

		if (packetStreamMediaType == AVMEDIA_TYPE_AUDIO) {
			audioPacketCount++;
		}
		if (packetStreamMediaType == AVMEDIA_TYPE_VIDEO) {
			videoPacketCount++;
		}



	}

	av_packet_free(&packet);

	std::cout << "Total Packets : " << readedPacketCount << "\n";
	std::cout << "Vidoe Packets : " << videoPacketCount << "\n";
	std::cout << "Audio Packets : " << audioPacketCount << "\n";
	return 0;
}


int pacePacket(const AVPacket* packet, AVRational intputTimeBase, PacingState& state) {
	


	if (packet->dts == AV_NOPTS_VALUE) {
		return 0;
	}
	int64_t dtsUs = av_rescale_q(packet->dts, intputTimeBase, AV_TIME_BASE_Q);
	if (!state.firstDtsFound) {
		state.firstDtsUs = dtsUs;
		state.pacingStartUs = av_gettime_relative();
		state.firstDtsFound = true;
	}

	int64_t targetTime = dtsUs - state.firstDtsUs;
	int64_t elapsdTime = av_gettime_relative() - state.pacingStartUs;
	int64_t waitUs = targetTime - elapsdTime;


	if (waitUs <= 0 ) {
		
		return 0;
	}
	if (waitUs >= UINT_MAX) {
		return AVERROR(ERANGE);;
	}


	int isWait = av_usleep(static_cast<unsigned int>(waitUs));

	if (isWait < 0) {
		return isWait;
	}
	return 0;

}




void closeOutput(AVFormatContext*& outputContext) {



	if (outputContext != nullptr) {


		if (!(outputContext->oformat->flags & AVFMT_NOFILE)) {
			if (outputContext->pb != nullptr) {
				avio_closep(&outputContext->pb);
			}
		}




		avformat_free_context(outputContext);
		outputContext = nullptr;

	}



}






void closeInput(AVFormatContext*& inputContext) {


	if (inputContext != nullptr) {
		avformat_close_input(&inputContext);

	}

}