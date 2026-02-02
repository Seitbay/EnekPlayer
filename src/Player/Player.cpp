#include <iostream>

#include "Player.h"

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavformat/avformat.h>
}


bool Player::open(const std::string& file) {
    stop();

    if (!demuxer_.open(file)) return false;
    if (!audioDecoder_.open(demuxer_.audioStream())) return false;

    /*audioOutput_.open(
        audioDecoder_.sampleRate(),
        audioDecoder_.channels()
    );*/

    const int sampleRate = audioDecoder_.sampleRate();
    const int channels   = audioDecoder_.channels();

    if (sampleRate <= 0 || channels <= 0) {
        std::cerr << "Player: invalid audio format "
                  << "(sampleRate=" << sampleRate
                  << ", channels=" << channels << ")\n";
        return false;
    }

    if (!audioOutput_.open(sampleRate, channels)) {
        std::cerr << "Player: failed to open audio output\n";
        return false;
    }


    audioResampler_.open(
        audioDecoder_.context(),
        audioOutput_.sampleRate(),
        audioOutput_.channels()
    );

    currentFile = file;
    m_state = PlayerState::Stopped;

    std::cout << "Opened file: " << file << "\n";
    return true;
}

void Player::play() {
    std::cout << "Playing\n";
    if (m_state == PlayerState::Playing) return;
    std::cout << "Still Playing\n";
    m_state = PlayerState::Playing;
    audioOutput_.pause(false);

    AVPacket* packet = av_packet_alloc();
    AVFrame*  frame  = av_frame_alloc();

    if (!packet || !frame) {
        std::cerr << "Failed to allocate packet/frame\n";
        return;
    }

    while (m_state != PlayerState::Stopped &&
        demuxer_.readPacket(packet)) {

        // === ПАУЗА ===
        while (m_state == PlayerState::Paused) {
            SDL_Delay(10);
        }

        if (packet->stream_index == demuxer_.audioStreamIndex()) {

            // send packet → decoder
            if (audioDecoder_.sendPacket(packet)) {

                // receive frames → resample → play
                while (audioDecoder_.receiveFrame(frame)) {

                    uint8_t* pcm = nullptr;
                    int size = audioResampler_.convert(frame, &pcm);

                    if (size > 0) {
                        audioOutput_.play(pcm, size);
                    }
                }
            }
        }

        av_packet_unref(packet);
    }
    std::cout << "End of file reached\n";
    // === Ждём, пока SDL доиграет буфер ===
    while (audioOutput_.queuedSize() > 0 &&
        m_state != PlayerState::Stopped) {
        SDL_Delay(50);
    }

    // === Очистка ===
    av_frame_free(&frame);
    av_packet_free(&packet);



    audioOutput_.clear();
    audioDecoder_.flush();
    m_state = PlayerState::Stopped;
}

void Player::pause() {
    if (m_state == PlayerState::Playing) {
        m_state = PlayerState::Paused;
        audioOutput_.pause(true);
        std::cout << "Paused\n";
    }
    else if (m_state == PlayerState::Paused) {
        m_state = PlayerState::Playing;
        audioOutput_.pause(false);
        std::cout << "Resumed\n";
    }
}

void Player::stop() {
    if (m_state != PlayerState::Stopped) {
        m_state = PlayerState::Stopped;
        audioOutput_.clear();
        audioDecoder_.flush();
        std::cout << "Stopped\n";
    }
}

PlayerState Player::state() const {
    return m_state;
}
