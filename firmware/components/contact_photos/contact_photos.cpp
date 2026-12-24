#include "contact_photos.h"

#include "pixels.h"
#include "photo_http.h"

#include "esphome/core/log.h"

#include <jpeg_decoder.h>
#include <lvgl_private.h>  // lv_image_cache_drop

#include <algorithm>
#include <cstring>

namespace esphome::contact_photos {

static const char *const TAG = "contact_photos";
static constexpr uint32_t LDAP_MS = 5000;

ContactPhotos::Pixels ContactPhotos::pixels_(int side) {
  // Better a letter on screen than using up the last internal memory.
  return Pixels(static_cast<uint16_t *>(heap_caps_malloc(side * side * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
}

void ContactPhotos::describe_(lv_image_dsc_t *dsc, const uint16_t *pixels, int side) {
  dsc->header.magic = LV_IMAGE_HEADER_MAGIC;
  dsc->header.cf = LV_COLOR_FORMAT_RGB565;
  dsc->header.w = dsc->header.h = side;
  dsc->header.stride = side * 2;
  dsc->data_size = side * side * 2;
  dsc->data = reinterpret_cast<const uint8_t *>(pixels);
}

void ContactPhotos::setup() {
  // Other core than the main loop, and a low priority: swiping comes first.
  this->set_task_core(0);
  this->set_task_priority(1);
  this->set_task_stack_in_psram(true);
  this->setup_worker_("contact_photos");
}

void ContactPhotos::dump_config() {
  ESP_LOGCONFIG(TAG, "Contact photos from Home Assistant:\n  Phonebook: %s:%u\n  Photos: %s",
                this->access_.host.c_str(), this->access_.port, this->access_.origin.c_str());
}

// ---------------------------------------------------------------- main loop

ContactPhotos::Picture *ContactPhotos::find_(const std::string &name) const {
  for (const auto &p : this->pictures_) {
    if (p->name == name)
      return p.get();
  }
  return nullptr;
}

void ContactPhotos::refresh(const std::vector<std::string> &names) {
  this->names_ = names;
  this->failures_ = 0;
  this->request_();
}

void ContactPhotos::request_() {
  if (this->is_failed())
    return;
  std::vector<Want> wants;
  for (const auto &name : this->names_) {
    const auto *p = this->find_(name);
    wants.push_back({name, p != nullptr ? p->tag : ""});
  }
  this->cancel_timeout("retry");
  this->lock_();
  this->wants_ = std::move(wants);
  this->requested_ = true;
  this->unlock_();
  this->wake_worker_();
}

void ContactPhotos::loop() {
  this->disable_loop();
  this->lock_();
  List fresh = std::move(this->fresh_);
  this->fresh_.clear();
  const bool done = this->done_;
  this->done_ = false;
  const Result result = this->result_;
  std::vector<Link> links = std::move(this->links_);
  this->links_.clear();
  this->unlock_();

  bool changed = false;
  auto wanted = [this](const std::string &name) {
    return std::find(this->names_.begin(), this->names_.end(), name) != this->names_.end();
  };
  for (auto &p : fresh) {
    if (!wanted(p->name))
      continue;
    describe_(&p->dsc, p->small.get(), SMALL);
    ESP_LOGI(TAG, "New photo for %s", p->name.c_str());
    auto old = std::find_if(this->pictures_.begin(), this->pictures_.end(),
                            [&](const auto &q) { return q->name == p->name; });
    if (old == this->pictures_.end()) {
      this->pictures_.push_back(std::move(p));
    } else {
      std::swap(*old, p);  // the old picture may still be on screen
      this->trash_.push_back(std::move(p));
    }
    changed = true;
  }

  if (done && result == Result::OK) {
    // Photo removed in Home Assistant, or contact gone: drop it here too.
    for (auto it = this->pictures_.begin(); it != this->pictures_.end();) {
      const bool exists = wanted((*it)->name) && std::any_of(links.begin(), links.end(), [&](const Link &l) {
                             return l.name == (*it)->name;
                           });
      if (exists) {
        ++it;
        continue;
      }
      ESP_LOGI(TAG, "Dropped the photo of %s", (*it)->name.c_str());
      this->trash_.push_back(std::move(*it));
      it = this->pictures_.erase(it);
      changed = true;
    }
  }

  if (done) {
    const bool complete =
        result == Result::OK && std::all_of(links.begin(), links.end(), [&](const Link &l) {
          const auto *p = this->find_(l.name);
          return !wanted(l.name) || (p != nullptr && p->tag == l.tag);
        });
    if (complete) {
      this->failures_ = 0;
      ESP_LOGI(TAG, "%u photos from Home Assistant", (unsigned) this->pictures_.size());
    } else {
      // Retry after 1 minute, then wait longer each time, up to 15 minutes.
      this->failures_ = std::min<uint8_t>(this->failures_ + 1, 4);
      const uint32_t minutes = std::min(15, 1 << (2 * (this->failures_ - 1)));
      ESP_LOGW(TAG, "Could not fetch the photos (%s), retrying in %u min",
               result == Result::OK ? "some photos are missing" : describe(result), (unsigned) minutes);
      this->set_timeout("retry", minutes * 60000, [this]() { this->request_(); });
    }
  }
  if (changed)
    this->updated_.trigger();
}

const lv_image_dsc_t *ContactPhotos::small(const std::string &name) const {
  const auto *p = this->find_(name);
  return p != nullptr ? &p->dsc : nullptr;
}

const lv_image_dsc_t *ContactPhotos::large(const std::string &name, bool match_start) {
  const Picture *p = this->find_(name);
  if (p == nullptr && match_start && !name.empty()) {
    for (const auto &q : this->pictures_) {
      if (q->name.rfind(name + " ", 0) == 0) {
        p = q.get();
        break;
      }
    }
  }
  if (p == nullptr)
    return nullptr;
  if (!this->large_)
    this->large_ = pixels_(LARGE);
  if (!this->large_)
    return nullptr;
  lv_image_cache_drop(&this->large_dsc_);
  scale(p->source.get(), SOURCE, this->large_.get(), LARGE, false);
  describe_(&this->large_dsc_, this->large_.get(), LARGE);
  return &this->large_dsc_;
}

void ContactPhotos::cleanup() {
  for (auto &p : this->trash_)
    lv_image_cache_drop(&p->dsc);
  this->trash_.clear();
}

// ---------------------------------------------------------------- worker task

std::unique_ptr<ContactPhotos::Picture> ContactPhotos::fetch_(const Link &link) {
  call_photo::Request req;
  if (!call_photo::make_request(link.url, this->access_.origin, req))
    return nullptr;
  constexpr size_t EXTRA = 16;  // the JPEG decoder reads a little past the end
  struct FreeBytes {
    void operator()(uint8_t *p) const { heap_caps_free(p); }
  };
  std::unique_ptr<uint8_t, FreeBytes> jpeg(
      static_cast<uint8_t *>(heap_caps_malloc(call_photo::MAX_JPEG + EXTRA, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
  if (!jpeg)
    return nullptr;
  size_t length = 0;
  const uint64_t deadline = phone_client::monotonic_ms() + call_photo::TIMEOUT_MS;
  if (this->stream_.connect(req.host, req.port, call_photo::TIMEOUT_MS))
    length = call_photo::receive_photo(this->stream_, req, jpeg.get(), deadline, [this]() { return !this->shutdown_.load(); });
  this->stream_.close();
  if (length < 4 || jpeg.get()[0] != 0xff || jpeg.get()[1] != 0xd8)
    return nullptr;
  std::memset(jpeg.get() + length, 0, EXTRA);

  esp_jpeg_image_cfg_t cfg{};
  cfg.indata = jpeg.get();
  cfg.indata_size = length;
  cfg.out_format = JPEG_IMAGE_FORMAT_RGB565;
  esp_jpeg_image_output_t info{};
  constexpr size_t BYTES = SOURCE * SOURCE * 2;
  auto fits = [&info]() { return info.width == SOURCE && info.height == SOURCE && info.output_len == BYTES; };
  if (esp_jpeg_get_image_info(&cfg, &info) != ESP_OK || !fits())
    return nullptr;
  auto upright = pixels_(SOURCE);
  auto picture = std::make_unique<Picture>();
  picture->source = pixels_(SOURCE);
  picture->small = pixels_(SMALL);
  if (!upright || !picture->source || !picture->small)
    return nullptr;
  cfg.outbuf = reinterpret_cast<uint8_t *>(upright.get());
  cfg.outbuf_size = BYTES;
  if (esp_jpeg_decode(&cfg, &info) != ESP_OK || !fits())
    return nullptr;
  rotate_ccw(upright.get(), picture->source.get(), SOURCE);
  scale(picture->source.get(), SOURCE, picture->small.get(), SMALL, true);
  picture->name = link.name;
  picture->tag = link.tag;
  return picture;
}

void ContactPhotos::worker_run_() {
  this->lock_();
  const bool requested = this->requested_;
  this->requested_ = false;
  std::vector<Want> wants = this->wants_;
  this->unlock_();
  if (!requested)
    return;
  std::vector<Link> links;
  const Result result = fetch_links(this->stream_, this->access_, &links, LDAP_MS);
  for (const auto &want : wants) {
    if (this->shutdown_.load())
      return;
    const auto link = std::find_if(links.begin(), links.end(), [&](const Link &l) { return l.name == want.name; });
    if (link == links.end() || link->tag == want.tag)
      continue;
    auto picture = this->fetch_(*link);
    if (!picture)
      continue;
    this->lock_();
    this->fresh_.push_back(std::move(picture));
    this->unlock_();
  }
  // Report everything at once, so the picker is rebuilt only once.
  this->lock_();
  this->links_ = std::move(links);
  this->result_ = result;
  this->done_ = true;
  this->unlock_();
  this->notify_main_();
}

}  // namespace esphome::contact_photos
