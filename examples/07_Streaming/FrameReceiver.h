#pragma once

// Receives JPEG frames from the PC over TCP.
//
//   ESP32 -> PC   "SIZE <w>x<h>\n"               once, after connecting: the frame size wanted
//   ESP32 -> PC   "JPG\n"                         request one frame
//   PC -> ESP32   'J' 'P' 'G' + uint32 length     7-byte header, length little endian
//                 <length bytes of JPEG>
//
// The ESP32 asks for every frame, so the PC never sends faster than the
// ESP32 can draw and nothing piles up in the buffers (low latency).
// The JPG part is the protocol of lovyan03's ESP32_ScreenShotReceiver.
//
// Copied from https://github.com/luisllamasbinaburo/ESP32-VideoStreaming, whose sender
// (a .NET console app) is the program to run on the PC.

#include <WiFi.h>

class FrameReceiver
{
public:
	static constexpr size_t MAX_JPEG_SIZE = 32 * 1024;        // a 128x128 frame is a few KB
	static constexpr unsigned long FRAME_TIMEOUT_MS = 1000;   // ask again after this long without data

	// width x height: the size of the frames the PC should send
	void begin(uint16_t port, int width, int height)
	{
		_width = width;
		_height = height;
		// On the heap, so it does not take static RAM
		if (!_jpeg) _jpeg = (uint8_t*)malloc(MAX_JPEG_SIZE);
		_server.begin(port);
		_server.setNoDelay(true);
	}

	bool hasClient() { return _client.connected(); }

	// Call it often. Returns true when a complete JPEG is in data() / size().
	// The data stays valid until the next call.
	bool poll(unsigned long now)
	{
		if (!_client.connected())
		{
			WiFiClient incoming = _server.accept();
			if (!incoming) return false;

			_client = incoming;
			_client.setNoDelay(true);
			_state = State::Header;
			_received = 0;
			_client.printf("SIZE %dx%d\n", _width, _height);
			requestNext(now);
			return false;
		}

		if (_client.available() > 0) _lastDataAt = now;

		if (_state == State::Header)
		{
			readInto(_header, sizeof(_header));
			if (_received < sizeof(_header))
			{
				if (_received == 0 && now - _requestedAt > FRAME_TIMEOUT_MS)
				{
					// The PC was not ready (or missed the request): ask again
					requestNext(now);
				}
				else if (_received > 0 && now - _lastDataAt > FRAME_TIMEOUT_MS)
				{
					Serial.println("Header timed out");
					_client.stop();
				}
				return false;
			}

			_size = _header[3] | (_header[4] << 8) | (_header[5] << 16) | ((uint32_t)_header[6] << 24);
			if (_header[0] != 'J' || _header[1] != 'P' || _header[2] != 'G' || _size == 0 || _size > MAX_JPEG_SIZE)
			{
				// Out of sync or too big: start again with a clean connection
				Serial.printf("Bad frame header (size %u), dropping the connection\n", (unsigned)_size);
				_client.stop();
				return false;
			}

			_state = State::Body;
			_received = 0;
		}

		readInto(_jpeg, _size);
		if (_received < _size)
		{
			if (now - _lastDataAt > FRAME_TIMEOUT_MS)
			{
				Serial.println("Frame timed out");
				_client.stop();
			}
			return false;
		}

		_state = State::Header;
		_received = 0;
		return true;
	}

	// Asks the PC for the next frame. Calling it right after poll() returns true,
	// before decoding, lets the PC capture and encode while the ESP32 draws.
	void requestNext(unsigned long now)
	{
		_client.print("JPG\n");
		_requestedAt = now;
	}

	const uint8_t* data() const { return _jpeg; }
	size_t size() const { return _size; }

private:
	enum class State { Header, Body };

	WiFiServer _server;
	WiFiClient _client;
	State _state = State::Header;
	uint8_t _header[7];
	uint8_t* _jpeg = nullptr;
	uint32_t _size = 0;
	uint32_t _received = 0;
	unsigned long _requestedAt = 0;
	unsigned long _lastDataAt = 0;
	int _width = 0, _height = 0;

	void readInto(uint8_t* buffer, uint32_t length)
	{
		const int available = _client.available();
		if (available <= 0 || _received >= length) return;

		const uint32_t wanted = length - _received;
		const int n = _client.read(buffer + _received, wanted < (uint32_t)available ? wanted : (uint32_t)available);
		if (n > 0) _received += n;
	}
};
