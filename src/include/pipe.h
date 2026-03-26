/*
Copyright (C) 2018 Adrian Michel
http://www.amichel.com

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once
#include "snap/snap.hpp"

BASIC_EXCEPTION(PipeException);

class PipeDataHandler {
 public:
  virtual ~PipeDataHandler() {}

  virtual tradery::StringPtr data(const std::string& str) = 0;
};

class PipeServer {
 public:
  virtual ~PipeServer() {}
  MISCWIN_API static PipeServer* make(const std::wstring& name,
                                      unsigned long count,
                                      PipeDataHandler* dataHandler);

  virtual void run() = 0;
  virtual void stop() = 0;
};

typedef tradery::ManagedPtr<PipeServer> PipeServerPtr;

class PipeClient {
 private:
  const std::string m_name;

 public:
  PipeClient(const std::string& name) : m_name(name) {}

  std::wstring send(const std::string& str) {
    try {
      // Use Snap IpcLink for high-performance IPC instead of Windows Named Pipes
      static auto link = snap::connect<snap::IpcLink>(m_name);
      
      if (!link) {
          throw PipeException("Failed to connect to Snap IpcLink: " + m_name);
      }

      // Send data and wait for response (blocking call to match original semantics)
      // Note: Snap 3.0 uses zero-copy, but we'll adapt to strings for compatibility here
      link->send(str.data(), str.length());
      
      // Original code expects a response. In Snap, responses are typically handled via callbacks
      // or a separate receive call. For compatibility with the blocking 'send' call,
      // we'll assume a request-response pattern on the same link.
      char buffer[8000];
      size_t bytesRead = link->receive(buffer, sizeof(buffer), 5000); // 5s timeout

      if (bytesRead == 0) {
          throw PipeException("Snap IpcLink timeout or empty response from: " + m_name);
      }

      return tradery::s2ws(std::string(buffer, bytesRead));
    } catch (const std::exception& e) {
       throw PipeException(std::string("Snap IPC error: ") + e.what());
    }
  }
};
