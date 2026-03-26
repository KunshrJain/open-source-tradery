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

#include "stdafx.h"
#include <pipe.h>
#include <boost/shared_array.hpp>
#include <strings.h>
#include "snap/snap.hpp"

#define BUFSIZE 5

enum { CONNECTING_STATE, READING_STATE, WRITING_STATE };

#define PIPE_TIMEOUT 5000

class PipeServerImpl : public PipeServer {
 private:
  const std::wstring& _name;
  const unsigned long _count;
  PipeDataHandler* m_dataHandler;
  bool _stop;
  std::wstring _pipeName;

 public:
  ~PipeServerImpl() {}

  PipeServerImpl(const std::wstring& name, unsigned long count,
                 PipeDataHandler* dataHandler)
      : _name(name),
        _count(count),
        m_dataHandler(dataHandler),
        _stop(false) {
    assert(dataHandler != 0);
    _pipeName = name;
  }

  void runServer() {
    try {
      // Create a Snap IpcLink server
      auto server = snap::listen<snap::IpcLink>(tradery::ws2s(_pipeName));
      
      if (!server) {
        LOG(log_error, "Failed to start Snap IpcLink server on: " << tradery::ws2s(_pipeName));
        return;
      }

      LOG(log_info, "Snap IpcLink server started on: " << tradery::ws2s(_pipeName));

      while (!_stop) {
        // Snap 3.0 server automatically handles incoming connections
        // We can process incoming requests using a handler or simple loop
        // For Tradery, we'll adapt to their PipeDataHandler
        
        char buffer[8000];
        auto link = server->accept(100); // 100ms timeout to check for _stop
        
        if (link) {
          size_t bytesRead = link->receive(buffer, sizeof(buffer), 1000);
          if (bytesRead > 0) {
            std::string request(buffer, bytesRead);
            tradery::StringPtr response = m_dataHandler->data(request);
            if (response) {
              link->send(response->data(), response->length());
            }
          }
        }
      }
    } catch (const std::exception& e) {
      LOG(log_error, "Snap PipeServer error: " << e.what());
    }
  }

  virtual void run() { runServer(); }

  virtual void stop() {
    _stop = true;
  }
};

PipeServer* PipeServer::make(const std::wstring& name, unsigned long count,
                             PipeDataHandler* dataHandler) {
  return new PipeServerImpl(name, count, dataHandler);
}
