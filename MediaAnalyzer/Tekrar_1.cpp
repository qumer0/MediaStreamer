#include<iostream>
#include<string>
#include<cstdio> // snprintf

extern "C" {
#include<libavutil/avutil.h>
#include<libavformat/avformat.h>
#include <libavcodec/packet.h>
#include<libavutil/mathematics.h>
}


void printtext(const char* a, const char* b) {
	std::cout << a << " : " << b << "\n";
}

void formatContext(AVFormatContext* inputContext) {

	if (inputContext->duration == AV_NOPTS_VALUE) {
		printtext("Duration", "Unknown");
	}
	else {
		double duration = inputContext->duration / static_cast<double>(AV_TIME_BASE);
		char buffer[50];
		std::snprintf(buffer, sizeof(buffer), "%f", duration);
		printtext("Duration", buffer);
	}

	double bitRate = inputContext->bit_rate / static_cast<double>(1000);

	if (bitRate == 0) {
		std::cout << "Bitrate : " << "Unknown" << "\n";
	}
	else {
		std::cout << "Bitrate : " << bitRate << "\n";
	}

	unsigned int nbStreams = inputContext->nb_streams;

	std::cout << "NB Streams : " << nbStreams << "\n";

	std::cout << "Name :" << inputContext->iformat->name << "\n";
	std::cout << "Long Name :" << inputContext->iformat->long_name << "\n";



	int videoCount = 0;
	int audioCount = 0;

	for (unsigned int i = 0; i < nbStreams;i++) {

		std::cout << "----------------------------"<<  "Stream " << i << "--------------------------------- \n";
		AVStream* stream = inputContext->streams[i];
		AVCodecParameters* codec = stream->codecpar;



		// av_get_media_type_string() ile media typeý otomatik enum deðerine göre str çevirebilirsin.
		// avcodec_get_name() ile codecin enum deðerini str çevirebilirsin.
		// av_fourcc_make_string() codeg_tag FourCC deðerini okunabilir hale çevirir,  AV_FOURCC_MAX_STRING_SIZE constantý ffmpeg maks gereken size deðerini verir 

		char buff[AV_FOURCC_MAX_STRING_SIZE];
		std::cout << "Index :" << stream->index << "\n";
		const char* mediatype = av_get_media_type_string(codec->codec_type);
		std::cout << "Type :" << (mediatype == nullptr ? "Unknown" : mediatype )<< "\n";
		std::cout << "Codec :" << avcodec_get_name(codec->codec_id) << "\n";
		std::cout << "Codec Tag :" << av_fourcc_make_string(buff, codec->codec_tag) << "\n";
		std::cout << "Bitrate : " << ((codec->bit_rate > 0 ? std::to_string(codec->bit_rate / (static_cast<double>(1000))) + " kbps" : "Unknown")) <<  " \n";

		if (codec->codec_type == AVMEDIA_TYPE_VIDEO) {
			videoCount++;

			std::cout << "Width :" << codec->width << "\n";
			std::cout << "Height :" << codec->height << "\n";
			double framerate = 0;
			if (stream->avg_frame_rate.den > 0 and stream->avg_frame_rate.num > 0) {
			framerate = av_q2d(stream->avg_frame_rate);

			}
			
			char buffer[50];
			std::snprintf(buffer, sizeof(buffer), "%.5f", framerate);
			std::cout << "FPS :" << (framerate==0 ? "Unknown ": buffer) << "\n";     //av_q2d() bu fonksiyon AVRational nesnesinde bulunan deðerleri kullanarak fps bilgisini döner. aslýnda double deðeri hesaplayýp döner burada fps hesaplamýþýz o yüzden.
			
			
			
		}
		else if (codec->codec_type == AVMEDIA_TYPE_AUDIO)
		{
			audioCount++;
			std::cout << "Sample Rate : " << codec->sample_rate << "\n";
			std::cout << "Channels : "    <<  codec->ch_layout.nb_channels << "\n";
			
			std::cout << "Frame Size : " << codec->frame_size << "\n";
			
		}


		std::cout << "Time Base : " << stream->time_base.num << "/" << stream->time_base.den << "\n";


	}

	std::cout << "----------------------------" << "Summary " << "--------------------------------- \n";
	std::cout << "Total Streams : " << nbStreams << "\n";
	std::cout << "Video Streams :" << videoCount << "\n";
	std::cout << "Audio Streams :" << audioCount << "\n";

}




void readPackets(AVFormatContext* inputContext) {


	AVPacket* packet = av_packet_alloc();

	if (packet == nullptr) {
		std::cout << "Paket oluþturulamadý" << "\n";

		return;
	}

	for (int i = 0; i < 20; i++) {
		int result = av_read_frame(inputContext, packet);
		if (result == 0) {
			AVStream* streamf = inputContext->streams[packet->stream_index];
			std::cout << "----------------------------------------- " <<  "Packet " << i << "------------------------------------------------ \n";
			std::cout << "Paketin stream indexi  :" << packet->stream_index << "\n";
			const char* mediaType =
				av_get_media_type_string(streamf->codecpar->codec_type);
			std::cout << "Media Type : " << (mediaType == nullptr ? "Unknown" : mediaType) << "\n";
			std::cout << "Time Base : " << streamf->time_base.num << "/" << streamf->time_base.den << "\n" << "\n";


			std::cout << "RAW PTS :" << (packet->pts) << "\n";
			std::cout << "RAW DTS :" << (packet->dts) << "\n";
			std::cout << "Raw Duration : " << packet->duration << "\n" << "\n";




			std::cout << "Packet boyutu : " << packet->size << "\n";



			bool isPts = false;
			bool isDts = false;
			if (packet->pts != AV_NOPTS_VALUE) {
				isPts = true;
			}
			if (packet->dts != AV_NOPTS_VALUE) {
				isDts = true;
			}


			double dtssec = 0;
			double ptssec = 0;
			if(isPts)
			ptssec = packet->pts * av_q2d(streamf->time_base);
			if(isDts)
			dtssec = packet->dts * av_q2d(streamf->time_base);



		/*	bool isPts = packet->pts != AV_NOPTS_VALUE;
			bool isDts = packet->dts != AV_NOPTS_VALUE;*/    // karþýlaþtýrma operatörleri direk bool dönderiyormuþ zaten bu þekilde daha kýsa yazýlavilir

			std::cout << "PTS Seconds :" << (!isPts ? "Unknown" : std::to_string(ptssec)) << "\n";
			std::cout << "DTS Seconds :" << (!isDts ? "Unknown" : std::to_string(dtssec)) << "\n";
			
			std::cout << "Duration Seconds :" << (packet->duration == 0 ? "Unknown" : std::to_string(packet->duration * av_q2d(streamf->time_base)) + " s ") << "\n\n";


			AVRational targetTimeBase = { 1,90000 };
			AVRational targetMicrosecondsBase =  AV_TIME_BASE_Q;
			 // av_packet_rescale_ts(packet, streamf->time_base, targetTimeBase); paketin PTS, DTS ve Duration deðerlerini hedef zaman birimine dönüþtürüyor.

			if (isPts && isDts) {
				int64_t ptsTranform = av_rescale_q(packet->pts, streamf->time_base, targetTimeBase);
				int64_t dtsTransform = av_rescale_q(packet->dts, streamf->time_base, targetTimeBase);
				int64_t durTransform = av_rescale_q(packet->duration, streamf->time_base, targetTimeBase);

				std::cout << "PTS 90kHz : " << ptsTranform << "\n";
				std::cout << "DTS 90kHz : " << dtsTransform << "\n";
				std::cout << "Duratin 90kHz : " << durTransform << "\n\n";

				std::cout << "PTS us   :" << av_rescale_q(packet->pts, streamf->time_base, targetMicrosecondsBase) << "\n";
				std::cout << "DTS us   :" << av_rescale_q(packet->dts, streamf->time_base, targetMicrosecondsBase) << "\n\n";
			}


			av_packet_unref(packet);

		}
		else if (result == AVERROR_EOF) {
			std::cout << "Dosyanýn Sonuna gelindi " << "\n";

			break;
		}
		else if (result == AVERROR(EAGAIN)) {
			std::cout << "Geçiçi olarak veri alýnamadý " << "\n";
			continue;
		}

		else {
			std::cout << i << " Frame okunurken hata" << "\n";
			break;
		}

		
	}
	av_packet_free(&packet);
}




int main() {


	const char* version = av_version_info();

	std::cout << "FFmpeg versiyonu : " << version << "\n";


	
	AVFormatContext* inputContext = nullptr;

	const char* url = "C:\\Users\\omerdogan\\source\\repos\\MediaAnalyzer\\video.mp4";

	int isFormatOpen = avformat_open_input(&inputContext, url, nullptr, nullptr);

	if (isFormatOpen >= 0) {
		printtext("Format acma basarili", "");
	}
	else {
		printtext("Format acmabasarisiz", "");
		avformat_close_input(&inputContext);
		return 1;
	}

	int isStreamInfo = avformat_find_stream_info(inputContext,nullptr);

	if (isStreamInfo >= 0) {

		printtext("Stream info acildi", "");
	}
	else {
		printtext("Stream info acilamadi", "");
		avformat_close_input(&inputContext);
		return 1;
	}

	formatContext(inputContext);


	readPackets(inputContext);

	avformat_close_input(&inputContext);


}

