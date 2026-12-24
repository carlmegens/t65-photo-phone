// Contact photos from Home Assistant for the photo picker.
#pragma once

#include "esphome/core/automation.h"
#include "esphome/components/phone_client/worker.h"
#include "phonebook.h"

#include <esp_heap_caps.h>
#include <lvgl.h>
#include <memory>
#include <string>
#include <vector>

namespace esphome::contact_photos {

// A worker task fetches and prepares the photos in the background. Only the main loop
// touches LVGL and the list of pictures.
class ContactPhotos : public phone_client::WorkerComponent {
 public:
  static constexpr int SOURCE = 256;    // size in which VoIP Stack stores a contact photo
  static constexpr int SMALL = 288;   // round face in the picker
  static constexpr int LARGE = 466;   // full screen during a call

  void set_server(const std::string &host, uint16_t port, uint16_t photo_port) {
    this->access_.host = host;
    this->access_.port = port;
    this->access_.origin = "http://" + host + ":" + std::to_string(photo_port);
  }
  void set_account(const std::string &username, const std::string &password, const std::string &base_dn) {
    this->access_.username = username;
    this->access_.password = password;
    this->access_.base_dn = base_dn;
  }
  Trigger<> *get_update_trigger() { return &this->updated_; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  // Checks for new photos of these contacts. on_update fires when something changed.
  void refresh(const std::vector<std::string> &names);

  // Photo of a contact, or nullptr. A picture stays valid until cleanup().
  const lv_image_dsc_t *small(const std::string &name) const;
  // There is one full-screen picture at a time: the previous one must be off the screen.
  // With match_start, "Anna" also matches "Anna mobile".
  const lv_image_dsc_t *large(const std::string &name, bool match_start);
  // Call this once no old pictures are on screen anymore.
  void cleanup();

 protected:
  struct Free {
    void operator()(uint16_t *p) const { heap_caps_free(p); }
  };
  using Pixels = std::unique_ptr<uint16_t, Free>;
  struct Picture {
    std::string name, tag;
    Pixels source, small;
    lv_image_dsc_t dsc{};
  };
  using List = std::vector<std::unique_ptr<Picture>>;
  struct Want {
    std::string name, tag;  // tag of the photo we already have
  };

  static Pixels pixels_(int side);
  static void describe_(lv_image_dsc_t *dsc, const uint16_t *pixels, int side);
  void worker_run_() override;
  std::unique_ptr<Picture> fetch_(const Link &link);
  Picture *find_(const std::string &name) const;
  void request_();

  Access access_;
  Trigger<> updated_;

  // Main loop only
  std::vector<std::string> names_;
  List pictures_, trash_;
  Pixels large_;
  lv_image_dsc_t large_dsc_{};
  uint8_t failures_{0};

  // Shared with the worker task, behind the lock
  std::vector<Want> wants_;
  bool requested_{false};
  List fresh_;
  std::vector<Link> links_;
  Result result_{Result::OK};
  bool done_{false};
};

}  // namespace esphome::contact_photos
