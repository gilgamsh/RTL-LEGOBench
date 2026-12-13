// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `event_storage`.
//
// RTL:      benchmark/library/rtl/event_storage.sv
// Contract: benchmark/library/contracts/event_storing_0001.json
//
// Architecture-level companion: one counter per event bit; overflow enabled
// wraps and disabled saturates; bypass selects i_data. Exposed untimed.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "event_storage_params.h"

namespace cbb_sc {
namespace event_storage {

struct EventRequest {
  bool en_overflow = false;
  std::uint64_t event = 0;
  std::uint64_t data = 0;
  bool bypass = false;
  std::uint64_t raddr = 0;
};

struct EventResponse {
  std::uint64_t data = 0;
};

inline std::ostream& operator<<(std::ostream& os, const EventRequest& request) {
  return os << "EventRequest{ovf=" << request.en_overflow
            << ",event=" << request.event << ",raddr=" << request.raddr << "}";
}

inline std::ostream& operator<<(std::ostream& os, const EventResponse& response) {
  return os << "EventResponse{data=" << response.data << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct EventContractView {
  struct StepView {
    std::uint64_t bank[P::kNumEvents] = {0, 0, 0, 0};

    void reset() {
      for (int i = 0; i < P::kNumEvents; ++i) bank[i] = 0;
    }

    EventResponse step(bool rst_n, const EventRequest& request) {
      if (!rst_n) {
        reset();
      } else {
        for (int i = 0; i < P::kNumEvents; ++i) {
          const std::uint64_t inc = (request.event >> i) & 1u;
          if (request.en_overflow) {
            bank[i] = (bank[i] + inc) & P::kStrMask;  // wraps
          } else if (bank[i] == P::kSaturation) {
            bank[i] = bank[i];  // saturates
          } else {
            bank[i] = (bank[i] + inc) & P::kStrMask;
          }
        }
      }
      EventResponse rsp;
      const std::uint64_t index = request.raddr % P::kNumEvents;
      rsp.data = request.bypass ? (request.data & P::kStrMask) : bank[index];
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EventStorageArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<EventRequest> req{"req"};
  sc_core::sc_fifo_out<EventResponse> rsp{"rsp"};

  SC_HAS_PROCESS(EventStorageArch);
  explicit EventStorageArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename EventContractView<P>::StepView view;
    while (true) {
      const EventRequest request = req.read();
      const EventResponse response = view.step(true, request);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace event_storage
}  // namespace cbb_sc
