#include "MediaRemuxer.h"
#include<iostream>
#include<vector>

extern "C" {
	#include<libavutil/avutil.h>
	#include<libavformat/avformat.h>
	#include<libavformat/avio.h>
	
}


int runMediaRemuxer() {
	std::cout << "Media Remuxer Started \n\n";


	const char* version = av_version_info();

	std::cout << "FFmeg Verison: " << version << "\n";


	const char* url = "C:\\Users\\omerdogan\\source\\repos\\MediaAnalyzer\\video.mp4";

	AVFormatContext* inputContext = nullptr;

	int formatOpen = avformat_open_input(&inputContext, url, nullptr, nullptr);

	if (formatOpen < 0) {
		std::cout << "Input Open : Fail";

		return 1;
	}

	std::cout << "Input Open : Success \n";

	int openStream = avformat_find_stream_info(inputContext, nullptr);

	if (openStream < 0) {
		std::cout << "Stream Info : Fail";
		avformat_close_input(&inputContext);
		return 1;
	}
	std::cout << "Stream Info : Success \n";
	
	unsigned int nbstream = inputContext->nb_streams;

	std::cout << "Total Streams :" << nbstream << "\n\n";


	AVFormatContext* outputContext = nullptr;



	std::cout << "\n";
	
	const char* outputUrl = "output.ts";
	int allocOut = avformat_alloc_output_context2(&outputContext, nullptr, "mpegts", outputUrl);

	if (allocOut < 0) {
		std::cout << "Output Context : Fail \n ";
		avformat_close_input(&inputContext);
		return 1;

	}

	std::cout << "Output Context : Success \n";



	std::cout << "Output Format :" << outputContext->oformat->name << "\n";
	std::cout << "Output Streams :" << outputContext->nb_streams << "\n";


	std::vector<int> streamMapping(nbstream, -1);



	for (unsigned int i = 0; i < nbstream; i++) {
		AVStream* outstream = avformat_new_stream(outputContext, nullptr);   // contexe yeni bir stream ekler 
		if (outstream != nullptr) {
			std::cout << "Output Stream Created :" << outstream->index << "\n";
			int iscopyCodec = avcodec_parameters_copy(outstream->codecpar, inputContext->streams[i]->codecpar);

			if (iscopyCodec >= 0) {
				std::cout << "Codec Copy Success \n";
				outstream->codecpar->codec_tag = 0;
				streamMapping[i] = outstream->index;
			}
			else {
				std::cout << "Codec Copy Failed \n";
				close_input_and_free_output(inputContext, outputContext);
				return 1;

			}

		}
		else {
			std::cout << "Output Stream Creation Failed \n";
			close_input_and_free_output(inputContext, outputContext);
			return 1;
		}

	}


	std::cout << "-----------------------Stream Mapping--------------------- \n";
	for (size_t i = 0; i < streamMapping.size(); i++) {   // .size() size_t deðerinde iþaretsiz bir deðer adöndürüyoer onu kullanmak daha mantýklý
		std::cout << "Input Stream : " << i << " -> Output Stream : " << streamMapping[i] << "\n";
	}
	std::cout << "---------------------------------------------------------- \n";


	std::cout << "Output Context Out :" << outputContext->oformat->name << "\n";
	std::cout << "Output Streams :" << outputContext->nb_streams << "\n";
	

	for (unsigned i = 0; i < outputContext->nb_streams; i++) {
		std::cout << "--------------Output Streams "<< i << " ---------------- \n";
		std::cout << "Media Type :" << av_get_media_type_string(outputContext->streams[i]->codecpar->codec_type) << "\n";
		std::cout << "Codec Name :" << avcodec_get_name(outputContext->streams[i]->codecpar->codec_id) << "\n\n";
	}


	

	if (!(outputContext->oformat->flags & AVFMT_NOFILE)) {
		int isIOOpen = avio_open(&outputContext->pb, outputUrl, AVIO_FLAG_WRITE);
		if (isIOOpen >= 0) {

			std::cout << "Output IO Open : Success \n";
			
		}
		else
		{
			std::cout << "Output IO Open : Failed \n";
			close_input_and_free_output(inputContext, outputContext);
			return 1;
		}
	}
	else {
		std::cout << "Output IO not created because muxer have it \n\n";
	}


	for (unsigned int i = 0; i < outputContext->nb_streams; i++) {
		 
		std::cout << i << ". Stream Time Base : " << outputContext->streams[i]->time_base.num << "/" << outputContext->streams[i]->time_base.den << "\n";

	}




	int isWHeader = avformat_write_header(outputContext, nullptr);

	if (isWHeader >= 0) {
		std::cout << "Write Header Success \n";
	}
	else {
		std::cout << "Write Header Failed \n";
		close_input_and_free_output(inputContext, outputContext);
		return 1;
	}

	for (unsigned int i = 0; i < outputContext->nb_streams; i++) {

		std::cout << i << ". Stream Time Base : " << outputContext->streams[i]->time_base.num << "/" << outputContext->streams[i]->time_base.den << "\n\n";

	}


	std::cout << "------------------------ Packet ------------------------- \n";


	AVPacket* packet = av_packet_alloc();



	if (packet == nullptr) {
		std::cout << "Packet Createtion Failed \n";
		close_input_and_free_output(inputContext,outputContext);
		return 1;
	}

	while (true) {

		int isReadFrame = av_read_frame(inputContext, packet);

		if (isReadFrame == 0)
		{

			int packetInputIndex = packet->stream_index;

			if (packetInputIndex < 0 || static_cast<size_t>(packetInputIndex) >= streamMapping.size()) { // vectoörü out of bounds hatasýndan korumak için kontrol , packetinpýtindex -1 olmaz nrmal þartlarda, frame okunmasa bile 0 olur alloc ile default deðeri ekstra bir kontrol yaptýk olasý bir memory corruption olursa ve deðer -1 gelirse out of bounds almamak için.. 
				av_packet_unref(packet);
				continue;

			}

			int outStreamIndex = streamMapping[packetInputIndex];



			if (outStreamIndex == -1) {   // kendi belirlediðimiz yapýda hangi stremlarýn mappleneceðine vectör içerisindeki deðerler ile karar vermiþtik -1 çýkmasý demek o streami outputa aktarmayacaðýz demek 
				av_packet_unref(packet);
				continue;
			}
			AVStream* inputstream = inputContext->streams[packetInputIndex];
			AVStream* outstream = outputContext->streams[outStreamIndex];

			std::cout << "------------------------------- Packet  ----------------------------- \n";

			std::cout << "Input Stream :" << packetInputIndex << "\n";
			std::cout << "Output Stream :" << outStreamIndex << "\n\n";

			std::cout << "Before rescale: \n";
			std::cout << "PTS : " << packet->pts << "\n";
			std::cout << "DTS : " << packet->dts << "\n";
			std::cout << "Duration : " << packet->duration << "\n\n";

			av_packet_rescale_ts(packet, inputstream->time_base, outstream->time_base);

			std::cout << "After rescale: \n";
			std::cout << "PTS : " << packet->pts << "\n";
			std::cout << "DTS : " << packet->dts << "\n";
			std::cout << "Duration : " << packet->duration << "\n\n";




			packet->stream_index = outStreamIndex; // paket artýk output contexe göre iþleyeceðiz o yüzden daha önce mapping yaptýðýmýz index deðerini pakete geçiriyoruz, þimdiki senaryoda in le out ayný index ama ileride farklý senaryolar olursa bu þekilde yapýlacak yine.

			packet->pos = -1; // paketin kaynak dosyadaki konumunu ifade ediyor, yeni dosyamýzda bu konum geçerli olmayacak bu yüzden bilinmiyor olarak iþarteliyoruz.


			  int iswriteFrame = av_interleaved_write_frame(outputContext, packet); // bu fonksiyon baþarýlý ya da baþarýsýz olsa bile paketin sahipliðini devralýyor ve içini boþaltýyor bu yüzden av_packet_unref çaðýrmak gerekmiyor
			  if (iswriteFrame == 0) {
				  std::cout << "Write Frame : Success \n";
				  
				  
			  }
			  else {
				  std::cout << "Write Frame: failed \n";
				  av_packet_free(&packet);
				  close_input_and_free_output(inputContext, outputContext);
				  return 1;
			  }


			
			std::cout << "-------------------------------------------------------------------------------- \n";
			// std::cout << "Packet : " << i << " : " << " Input " << packetInputIndex << " -> " << "Output " << outStreamIndex << " | Size :" << packet->size << " bytes \n";


			
		}
		else if (isReadFrame == AVERROR_EOF) {
			std::cout << "Read Packet Error : End of File \n ";
			
			break;
		}
		else if (isReadFrame == AVERROR(EAGAIN)) {
			std::cout << "Read Packet Error : Packet not recieved for temporary \n";
			continue;
		}
		else {
			std::cout << "Read Packet Error : Unknown \n ";
			av_packet_free(&packet);
			close_input_and_free_output(inputContext, outputContext);
			return 1;
		}

	}

	av_packet_free(&packet);



	int iswriteTrailer = av_write_trailer(outputContext);

	if (iswriteTrailer >= 0) {
		std::cout << "Trailer Write Success \n";

	}
	else {
		std::cout << "Trailer Write Failed \n";
		close_input_and_free_output(inputContext, outputContext);
		return 1;

	}

	
	close_input_and_free_output(inputContext, outputContext);

	return 0;
}

void close_input_and_free_output(AVFormatContext*& inputContext, AVFormatContext*& outputContext) {

	
	if (inputContext != nullptr) {
			avformat_close_input(&inputContext);
	}

	if (outputContext != nullptr) {

		if (outputContext->pb != nullptr &&!(outputContext->oformat->flags & AVFMT_NOFILE)) {

			avio_closep(&outputContext->pb);
			
		}
		
		avformat_free_context(outputContext);
		outputContext = nullptr;
	}
		
		
		


}